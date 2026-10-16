using System;
using System.ComponentModel;
using System.Runtime.InteropServices;

namespace BackUpTime.Deployment {
    public static class ServiceRegistration {
        private const uint ManagerConnectCreate = 3, ServiceAllAccess = 0xf01ff,
            OwnProcess = 0x10, StartDisabled = 4, ErrorNormal = 1, NoChange = 0xffffffff;
        private const int ServiceDoesNotExist = 1060;
        [DllImport("advapi32.dll", CharSet = CharSet.Unicode, SetLastError = true)]
        private static extern IntPtr OpenSCManager(string machine, string database, uint access);
        [DllImport("advapi32.dll", CharSet = CharSet.Unicode, SetLastError = true)]
        private static extern IntPtr OpenService(IntPtr manager, string name, uint access);
        [DllImport("advapi32.dll", CharSet = CharSet.Unicode, SetLastError = true)]
        private static extern IntPtr CreateService(IntPtr manager, string name, string display, uint access,
            uint type, uint start, uint error, string binary, string group, IntPtr tag, string dependencies, string account, string password);
        [DllImport("advapi32.dll", CharSet = CharSet.Unicode, SetLastError = true)]
        private static extern bool ChangeServiceConfig(IntPtr service, uint type, uint start, uint error,
            string binary, string group, IntPtr tag, string dependencies, string account, string password, string display);
        [DllImport("advapi32.dll")]
        private static extern bool CloseServiceHandle(IntPtr handle);

        // Invoked only by the explicit elevated -Apply entry point. Policy and
        // existing service identity are checked by the workflow before this call.
        public static void ConfigureDisabled(string executable) {
            string full = PathPins.Ordinary(executable);
            string binary = "\"" + full + "\"";
            IntPtr manager = OpenSCManager(null, null, ManagerConnectCreate);
            if (manager == IntPtr.Zero) throw new Win32Exception();
            IntPtr service = IntPtr.Zero;
            try {
                service = OpenService(manager, "BackUpTime", ServiceAllAccess);
                if (service == IntPtr.Zero) {
                    int error = Marshal.GetLastWin32Error();
                    if (error != ServiceDoesNotExist) throw new Win32Exception(error);
                    service = CreateService(manager, "BackUpTime", "BackUpTime", ServiceAllAccess, OwnProcess,
                        StartDisabled, ErrorNormal, binary, null, IntPtr.Zero, null, @"NT AUTHORITY\LocalService", null);
                    if (service == IntPtr.Zero) throw new Win32Exception();
                } else if (!ChangeServiceConfig(service, NoChange, StartDisabled, ErrorNormal, binary, null,
                    IntPtr.Zero, null, @"NT AUTHORITY\LocalService", null, "BackUpTime")) throw new Win32Exception();
            } finally {
                if (service != IntPtr.Zero) CloseServiceHandle(service);
                CloseServiceHandle(manager);
            }
        }
    }
}
