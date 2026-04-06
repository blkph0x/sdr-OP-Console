using System;
using System.Runtime.InteropServices;

namespace Sdr.WindowsShell.Interop
{
    public static class NativeAudioBridge
    {
        private const string DllName = "sdr_audio_bridge";

        [StructLayout(LayoutKind.Sequential, CharSet = CharSet.Ansi)]
        public struct AudioDeviceInfo
        {
            public uint StructSize;
            public uint AbiVersion;
            [MarshalAs(UnmanagedType.ByValTStr, SizeConst = 128)]
            public string Id;
            [MarshalAs(UnmanagedType.ByValTStr, SizeConst = 128)]
            public string Name;
            public uint IsDefault;
            public uint IsVirtual;
            public uint Direction;
        }

        [StructLayout(LayoutKind.Sequential)]
        public struct PlaybackHandle
        {
            public ulong Value;
        }

        [StructLayout(LayoutKind.Sequential)]
        public struct PlaybackHealth
        {
            public uint StructSize;
            public uint AbiVersion;
            public uint Started;
            public uint DeviceLost;
            public ulong PushedFrames;
            public ulong RenderedFrames;
            public ulong DroppedFrames;
            public ulong Underruns;
            public ulong Overruns;
            public float LevelPeak;
            public float LevelRms;
        }

        [DllImport(DllName, CallingConvention = CallingConvention.Cdecl)]
        public static extern int sdr_audio_list_output_devices(IntPtr rows, ref uint count);

        [DllImport(DllName, CallingConvention = CallingConvention.Cdecl)]
        public static extern int sdr_audio_playback_create(string deviceId, uint sampleRate, uint channels, out PlaybackHandle handle);

        [DllImport(DllName, CallingConvention = CallingConvention.Cdecl)]
        public static extern int sdr_audio_playback_start(PlaybackHandle handle);

        [DllImport(DllName, CallingConvention = CallingConvention.Cdecl)]
        public static extern int sdr_audio_playback_stop(PlaybackHandle handle);

        [DllImport(DllName, CallingConvention = CallingConvention.Cdecl)]
        public static extern int sdr_audio_playback_destroy(PlaybackHandle handle);

        [DllImport(DllName, CallingConvention = CallingConvention.Cdecl)]
        public static extern int sdr_audio_playback_get_health(PlaybackHandle handle, out PlaybackHealth health);

        [DllImport(DllName, CallingConvention = CallingConvention.Cdecl)]
        public static extern IntPtr sdr_audio_last_error_message();
    }
}
