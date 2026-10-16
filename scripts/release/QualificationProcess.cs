using System;
using System.ComponentModel;
using System.Diagnostics;
using System.Runtime.InteropServices;
using System.Text;
using System.Threading;

namespace BackUpTime.Qualification {
    public sealed class ProcessResult {
        public int ExitCode;
        public bool TimedOut, UnexpectedChildren, AllProcessesExited;
        public long ElapsedMs, PeakJobMemoryBytes, UserTime100ns, KernelTime100ns;
        public uint TotalProcesses;
        public string BootstrapOutput;
    }

    public static class ContainedProcess {
        private const int ExtendedInformation = 9, BasicAccounting = 1;
        private const uint KillOnJobClose = 0x2000, AbortedExit = 125;
        [StructLayout(LayoutKind.Sequential)]
        private struct BasicLimits {
            public long ProcessTime, JobTime;
            public uint Flags;
            public UIntPtr MinimumWorkingSet, MaximumWorkingSet;
            public uint ActiveLimit;
            public UIntPtr Affinity;
            public uint Priority, Scheduling;
        }
        [StructLayout(LayoutKind.Sequential)]
        private struct IoCounters {
            public ulong ReadOperations, WriteOperations, OtherOperations, ReadBytes, WriteBytes, OtherBytes;
        }
        [StructLayout(LayoutKind.Sequential)]
        private struct ExtendedLimits {
            public BasicLimits Basic;
            public IoCounters Io;
            public UIntPtr ProcessMemory, JobMemory, PeakProcessMemory, PeakJobMemory;
        }
        [StructLayout(LayoutKind.Sequential)]
        private struct Accounting {
            public long UserTime, KernelTime, PeriodUserTime, PeriodKernelTime;
            public uint PageFaults, TotalProcesses, ActiveProcesses, TerminatedProcesses;
        }
        [DllImport("kernel32.dll", CharSet = CharSet.Unicode, SetLastError = true)]
        private static extern IntPtr CreateJobObject(IntPtr security, string name);
        [DllImport("kernel32.dll", SetLastError = true)]
        private static extern bool SetInformationJobObject(IntPtr job, int type, ref ExtendedLimits limits, int size);
        [DllImport("kernel32.dll", SetLastError = true)]
        private static extern bool QueryInformationJobObject(IntPtr job, int type, out Accounting info, int size, IntPtr returned);
        [DllImport("kernel32.dll", SetLastError = true)]
        private static extern bool QueryInformationJobObject(IntPtr job, int type, out ExtendedLimits info, int size, IntPtr returned);
        [DllImport("kernel32.dll", SetLastError = true)]
        private static extern bool AssignProcessToJobObject(IntPtr job, IntPtr process);
        [DllImport("kernel32.dll", SetLastError = true)]
        private static extern bool TerminateJobObject(IntPtr job, uint exitCode);
        [DllImport("kernel32.dll")]
        private static extern bool CloseHandle(IntPtr handle);

        private static Accounting ReadAccounting(IntPtr job) {
            Accounting info;
            if (!QueryInformationJobObject(job, BasicAccounting, out info, Marshal.SizeOf(typeof(Accounting)), IntPtr.Zero))
                throw new Win32Exception();
            return info;
        }

        // The command runs only after assignment. No breakaway flags, name-based
        // process killing, service controls or machine settings are used.
        public static ProcessResult Run(string command, string workingDirectory, int timeoutMs) {
            if (!Environment.Is64BitProcess || timeoutMs < 100 || String.IsNullOrWhiteSpace(command))
                throw new ArgumentException("An x64 bounded qualification command is required.");
            if (Marshal.SizeOf(typeof(ExtendedLimits)) != 144 || Marshal.SizeOf(typeof(Accounting)) != 48)
                throw new InvalidOperationException("Unexpected x64 job structure layout.");
            IntPtr job = CreateJobObject(IntPtr.Zero, null);
            if (job == IntPtr.Zero) throw new Win32Exception();
            Process process = null;
            bool assigned = false;
            var watch = Stopwatch.StartNew();
            try {
                var limits = new ExtendedLimits();
                limits.Basic.Flags = KillOnJobClose;
                if (!SetInformationJobObject(job, ExtendedInformation, ref limits, Marshal.SizeOf(typeof(ExtendedLimits))))
                    throw new Win32Exception();
                string name = @"Local\BackUpTime.Qualification." + Guid.NewGuid().ToString("N");
                using (var ready = new EventWaitHandle(false, EventResetMode.ManualReset, name)) {
                    string bootstrap = "$ErrorActionPreference='Stop'; $gate=[Threading.EventWaitHandle]::OpenExisting('" + name +
                        "'); try { if (-not $gate.WaitOne(30000)) { exit 125 } } finally { $gate.Dispose() }; " + command;
                    var start = new ProcessStartInfo();
                    start.FileName = System.IO.Path.Combine(Environment.SystemDirectory, @"WindowsPowerShell\v1.0\powershell.exe");
                    start.Arguments = "-NoProfile -NonInteractive -ExecutionPolicy Bypass -EncodedCommand " +
                        Convert.ToBase64String(Encoding.Unicode.GetBytes(bootstrap));
                    start.WorkingDirectory = workingDirectory;
                    start.UseShellExecute = false;
                    start.CreateNoWindow = true;
                    start.RedirectStandardOutput = true;
                    start.RedirectStandardError = true;
                    start.EnvironmentVariables["MSBUILDDISABLENODEREUSE"] = "1";
                    start.EnvironmentVariables["MSBUILDUSESERVER"] = "0";
                    start.EnvironmentVariables["DOTNET_CLI_USE_MSBUILD_SERVER"] = "0";
                    process = Process.Start(start);
                    var output = process.StandardOutput.ReadToEndAsync();
                    var errors = process.StandardError.ReadToEndAsync();
                    if (!AssignProcessToJobObject(job, process.Handle)) throw new Win32Exception();
                    assigned = true;
                    ready.Set();
                    var result = new ProcessResult();
                    while (!process.WaitForExit(100)) {
                        if (watch.ElapsedMilliseconds >= timeoutMs) { result.TimedOut = true; break; }
                    }
                    if (result.TimedOut) {
                        if (!TerminateJobObject(job, AbortedExit)) throw new Win32Exception();
                    } else {
                        result.ExitCode = process.ExitCode;
                        // Root notification may precede job accounting and the
                        // console host's normal exit. Allow a bounded tree drain;
                        // this never reruns work or changes its native exit code.
                        var naturalDrain = Stopwatch.StartNew();
                        while (ReadAccounting(job).ActiveProcesses != 0 && naturalDrain.ElapsedMilliseconds < 1000)
                            Thread.Sleep(25);
                        result.UnexpectedChildren = ReadAccounting(job).ActiveProcesses != 0;
                        if (result.UnexpectedChildren && !TerminateJobObject(job, AbortedExit)) throw new Win32Exception();
                    }
                    var drain = Stopwatch.StartNew();
                    while (ReadAccounting(job).ActiveProcesses != 0 && drain.ElapsedMilliseconds < 5000) Thread.Sleep(25);
                    var accounting = ReadAccounting(job);
                    result.AllProcessesExited = accounting.ActiveProcesses == 0;
                    if (!result.AllProcessesExited || !process.WaitForExit(5000)) throw new InvalidOperationException("Qualification child drain is unverified.");
                    if (!output.Wait(5000) || !errors.Wait(5000)) throw new InvalidOperationException("Qualification output drain is unverified.");
                    result.BootstrapOutput = output.Result + errors.Result;
                    if (result.BootstrapOutput.Length > 65536) throw new InvalidOperationException("Unexpected bootstrap output size.");
                    result.ExitCode = result.TimedOut ? 124 : result.ExitCode;
                    result.ElapsedMs = watch.ElapsedMilliseconds;
                    result.TotalProcesses = accounting.TotalProcesses;
                    result.UserTime100ns = accounting.UserTime;
                    result.KernelTime100ns = accounting.KernelTime;
                    ExtendedLimits observed;
                    if (!QueryInformationJobObject(job, ExtendedInformation, out observed, Marshal.SizeOf(typeof(ExtendedLimits)), IntPtr.Zero))
                        throw new Win32Exception();
                    result.PeakJobMemoryBytes = checked((long)observed.PeakJobMemory.ToUInt64());
                    return result;
                }
            } finally {
                if (assigned) {
                    // Includes setup/output exceptions. Terminate only this job;
                    // closing its last handle also prevents surviving descendants.
                    TerminateJobObject(job, AbortedExit);
                } else if (process != null) {
                    // The bootstrap has not been released and cannot spawn work.
                    try { if (!process.HasExited) { process.Kill(); process.WaitForExit(5000); } } catch (InvalidOperationException) { }
                }
                CloseHandle(job);
                if (process != null) process.Dispose();
            }
        }
    }
}
