using System;
using System.Collections.Generic;
using System.Runtime.InteropServices;
using Sdr.WindowsShell.Interop;
using Sdr.WindowsShell.ViewModels;

namespace Sdr.WindowsShell.Services
{
    public sealed class AudioRepository
    {
        public IReadOnlyList<AudioDeviceViewModel> GetOutputDevices()
        {
            uint count = 0;
            var rc = NativeAudioBridge.sdr_audio_list_output_devices(IntPtr.Zero, ref count);
            if (rc != 0)
            {
                throw new InvalidOperationException(Marshal.PtrToStringAnsi(NativeAudioBridge.sdr_audio_last_error_message()) ?? "native audio enumeration failed");
            }
            if (count == 0) return Array.Empty<AudioDeviceViewModel>();

            int size = Marshal.SizeOf<NativeAudioBridge.AudioDeviceInfo>();
            IntPtr buffer = Marshal.AllocHGlobal(size * (int)count);
            try
            {
                rc = NativeAudioBridge.sdr_audio_list_output_devices(buffer, ref count);
                if (rc != 0)
                {
                    throw new InvalidOperationException(Marshal.PtrToStringAnsi(NativeAudioBridge.sdr_audio_last_error_message()) ?? "native audio enumeration failed");
                }
                var items = new List<AudioDeviceViewModel>();
                for (int i = 0; i < count; i++)
                {
                    IntPtr rowPtr = IntPtr.Add(buffer, i * size);
                    var row = Marshal.PtrToStructure<NativeAudioBridge.AudioDeviceInfo>(rowPtr);
                    items.Add(new AudioDeviceViewModel
                    {
                        Id = row.Id,
                        Name = row.Name,
                        IsDefault = row.IsDefault != 0,
                        IsVirtual = row.IsVirtual != 0
                    });
                }
                return items;
            }
            finally
            {
                Marshal.FreeHGlobal(buffer);
            }
        }
    }
}
