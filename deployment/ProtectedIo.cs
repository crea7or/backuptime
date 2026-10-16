using System;
using System.Collections.Generic;
using System.ComponentModel;
using System.IO;
using System.Runtime.InteropServices;
using System.Security.AccessControl;
using Microsoft.Win32.SafeHandles;

namespace BackUpTime.Deployment {
    // No-follow handles pin every path component. These helpers do not enroll
    // accounts or install services; native tests use disposable directories.
    public sealed class PathPins : IDisposable {
        private readonly List<SafeFileHandle> handles = new List<SafeFileHandle>();
        [StructLayout(LayoutKind.Sequential)]
        private struct FileInfo {
            public uint Attributes;
            public System.Runtime.InteropServices.ComTypes.FILETIME Creation, Access, Write;
            public uint Volume, SizeHigh, SizeLow, Links, IndexHigh, IndexLow;
        }
        [StructLayout(LayoutKind.Sequential)]
        private struct SecurityAttributes {
            public int Length;
            public IntPtr Descriptor;
            public int Inherit;
        }
        [DllImport("kernel32.dll", CharSet = CharSet.Unicode, SetLastError = true)]
        private static extern SafeFileHandle CreateFile(string path, uint access, uint share,
            IntPtr security, uint creation, uint flags, IntPtr template);
        [DllImport("kernel32.dll", SetLastError = true)]
        private static extern bool GetFileInformationByHandle(SafeFileHandle handle, out FileInfo info);
        [DllImport("kernel32.dll", CharSet = CharSet.Unicode, SetLastError = true)]
        private static extern uint GetFileAttributes(string path);
        private const uint OpenExisting = 3, OpenAlways = 4, ReadAttributes = 0x80,
            ReadControl = 0x20000, GenericRead = 0x80000000, GenericWrite = 0x40000000,
            ShareReadWrite = 3, OpenReparse = 0x200000, BackupSemantics = 0x2000000,
            ReparsePoint = 0x400, DirectoryAttribute = 0x10;

        public static string Ordinary(string path) {
            if (String.IsNullOrWhiteSpace(path) || path.IndexOf('"') >= 0 ||
                path.StartsWith(@"\\") || !Path.IsPathRooted(path))
                throw new IOException("An absolute local ordinary path is required.");
            string input = path.Replace('/', '\\').TrimEnd('\\');
            if (input.Length < 3 || !Char.IsLetter(input[0]) || input[1] != ':' || input[2] != '\\' || input.Substring(2).Contains(":"))
                throw new IOException("Device paths and alternate streams are refused.");
            foreach (string part in input.Substring(3).Split('\\')) {
                if (part.Length == 0 || part.EndsWith(".") || part.EndsWith(" "))
                    throw new IOException("Ambiguous path component.");
                string stem = part.Split('.')[0].ToUpperInvariant();
                if (stem == "CON" || stem == "PRN" || stem == "AUX" || stem == "NUL" ||
                    (stem.Length == 4 && (stem.StartsWith("COM") || stem.StartsWith("LPT")) && stem[3] >= '0' && stem[3] <= '9'))
                    throw new IOException("Reserved device path component.");
            }
            return Path.GetFullPath(input);
        }
        public static bool Exists(string path) {
            uint attributes = GetFileAttributes(Ordinary(path));
            if (attributes != UInt32.MaxValue) return true;
            int error = Marshal.GetLastWin32Error();
            if (error == 2 || error == 3) return false;
            throw new Win32Exception(error);
        }
        private SafeFileHandle Pin(string path, bool directory, uint access, uint sharing, uint creation, FileSecurity security = null) {
            if (handles.Count >= 16384) throw new IOException("Deployment directory guard limit.");
            // FILE_LIST_DIRECTORY participates in delete sharing checks. An
            // attributes-only directory handle does not protect its name.
            SafeFileHandle handle;
            IntPtr attributes = IntPtr.Zero;
            GCHandle descriptor = new GCHandle();
            try {
                if (security != null) {
                    descriptor = GCHandle.Alloc(security.GetSecurityDescriptorBinaryForm(), GCHandleType.Pinned);
                    var data = new SecurityAttributes { Length = Marshal.SizeOf(typeof(SecurityAttributes)), Descriptor = descriptor.AddrOfPinnedObject() };
                    attributes = Marshal.AllocHGlobal(data.Length);
                    Marshal.StructureToPtr(data, attributes, false);
                }
                handle = CreateFile(path, access | ReadAttributes | ReadControl | (directory ? 1U : 0U), sharing,
                    attributes, creation, OpenReparse | BackupSemantics, IntPtr.Zero);
                if (handle.IsInvalid) { int error = Marshal.GetLastWin32Error(); handle.Dispose(); throw new Win32Exception(error); }
            } finally {
                if (attributes != IntPtr.Zero) Marshal.FreeHGlobal(attributes);
                if (descriptor.IsAllocated) descriptor.Free();
            }
            FileInfo info;
            if (!GetFileInformationByHandle(handle, out info) || (info.Attributes & ReparsePoint) != 0 ||
                ((info.Attributes & DirectoryAttribute) != 0) != directory || (!directory && info.Links != 1)) {
                handle.Dispose(); throw new IOException("Linked or unexpected deployment object.");
            }
            handles.Add(handle);
            return handle;
        }
        public void Directory(string path) {
            string full = Ordinary(path), root = Path.GetPathRoot(full);
            Pin(root, true, 0, ShareReadWrite, OpenExisting);
            string current = root;
            foreach (string part in full.Substring(root.Length).Split('\\')) {
                current = Path.Combine(current, part);
                Pin(current, true, 0, ShareReadWrite, OpenExisting);
            }
        }
        public void File(string path) {
            string full = Ordinary(path);
            Directory(Path.GetDirectoryName(full));
            Pin(full, false, 0, 1, OpenExisting);
        }
        public static FileStream Exclusive(string path) {
            return Exclusive(path, null);
        }
        public static FileStream Exclusive(string path, FileSecurity security) {
            string full = Ordinary(path);
            // Caller retains directory pins and verifies protected ACLs first.
            var pins = new PathPins();
            try {
                var handle = pins.Pin(full, false, GenericRead | GenericWrite | (security == null ? 0U : 0xc0000U), 0, OpenAlways, security);
                pins.handles.Remove(handle);
                var stream = new FileStream(handle, FileAccess.ReadWrite);
                try { if (security != null) stream.SetAccessControl(security); return stream; }
                catch { stream.Dispose(); throw; }
            } finally { pins.Dispose(); }
        }
        public static byte[] Read(string path, int maximum) {
            using (var pins = new PathPins()) {
                string full = Ordinary(path);
                pins.Directory(Path.GetDirectoryName(full));
                var handle = pins.Pin(full, false, GenericRead, 1, OpenExisting);
                pins.handles.Remove(handle);
                using (var input = new FileStream(handle, FileAccess.Read)) {
                    if (input.Length > maximum) throw new IOException("Deployment file size limit.");
                    byte[] bytes = new byte[(int)input.Length];
                    int offset = 0;
                    while (offset < bytes.Length) {
                        int count = input.Read(bytes, offset, bytes.Length - offset);
                        if (count == 0) throw new EndOfStreamException();
                        offset += count;
                    }
                    return bytes;
                }
            }
        }
        public static void WriteNew(string path, byte[] bytes) {
            WriteNew(path, bytes, null);
        }
        public static void WriteNew(string path, byte[] bytes, FileSecurity security) {
            using (var pins = new PathPins()) {
                string full = Ordinary(path);
                pins.Directory(Path.GetDirectoryName(full));
                using (var output = security == null ? new FileStream(full, FileMode.CreateNew, FileAccess.Write, FileShare.None) :
                    new FileStream(full, FileMode.CreateNew, FileSystemRights.Write, FileShare.None, 4096, FileOptions.None, security)) {
                    output.Write(bytes, 0, bytes.Length);
                    output.Flush(true);
                }
            }
        }
        public static void Publish(string path, byte[] bytes) {
            Publish(path, bytes, null);
        }
        public static void Publish(string path, byte[] bytes, FileSecurity security) {
            using (var pins = new PathPins()) {
                string full = Ordinary(path);
                pins.Directory(Path.GetDirectoryName(full));
                string temporary = full + "." + Guid.NewGuid().ToString("D") + ".tmp";
                WriteNew(temporary, bytes, security);
                // Only trusted administrators/service can change this directory.
                // Verify an existing name before replacement; no retries/fallback.
                if (System.IO.File.Exists(full)) {
                    using (var target = new PathPins()) { target.File(full); }
                    System.IO.File.Replace(temporary, full, null);
                } else {
                    System.IO.File.Move(temporary, full);
                }
                if (security != null) {
                    // ReplaceFile preserves the previous target ACL. Enforce the
                    // intended policy and verify bytes before any activation.
                    System.IO.File.SetAccessControl(full, security);
                    byte[] actual = Read(full, bytes.Length);
                    if (actual.Length != bytes.Length) throw new IOException("Published policy length changed.");
                    for (int index = 0; index < bytes.Length; ++index)
                        if (actual[index] != bytes[index]) throw new IOException("Published policy bytes changed.");
                }
                // On publication failure the owned temporary remains as evidence.
                // Never clean a successfully published name on a later failure.
            }
        }
        public void Dispose() {
            for (int index = handles.Count - 1; index >= 0; --index) handles[index].Dispose();
            handles.Clear();
        }
    }
}
