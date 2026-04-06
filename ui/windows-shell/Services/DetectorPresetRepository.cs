using System;
using System.Linq;
using Sdr.WindowsShell.Interop;
using Sdr.WindowsShell.ViewModels;

namespace Sdr.WindowsShell.Services;

public sealed class DetectorPresetRepository
{
    public bool TrySave(string path, DetectorPresetViewModel preset)
    {
        try
        {
            var nativePreset = new NativeDetectorBridge.DetectorPresetNative
            {
                Name = preset.Name,
                DetectorId = preset.DetectorId,
                Enabled = preset.Enabled ? 1 : 0,
                ParameterCount = (UIntPtr)preset.Parameters.Count,
            };
            var nativeParams = preset.Parameters.Select(p => new NativeDetectorBridge.DetectorParameterNative { Key = p.Key, Value = p.Value.ToString("0.###") }).ToArray();
            return NativeDetectorBridge.sdr_detector_preset_save(path, nativePreset, nativeParams, (UIntPtr)nativeParams.Length) == 0;
        }
        catch (DllNotFoundException)
        {
            return false;
        }
    }

    public bool TryLoad(string path, DetectorPresetViewModel preset)
    {
        try
        {
            var parameters = new NativeDetectorBridge.DetectorParameterNative[32];
            if (NativeDetectorBridge.sdr_detector_preset_load(path, out var nativePreset, parameters, (UIntPtr)parameters.Length, out var count) != 0)
            {
                return false;
            }

            preset.Name = nativePreset.Name;
            preset.DetectorId = nativePreset.DetectorId;
            preset.Enabled = nativePreset.Enabled != 0;
            preset.Parameters.Clear();
            for (var i = 0; i < (int)count; ++i)
            {
                _ = double.TryParse(parameters[i].Value, out var value);
                preset.Parameters.Add(new DetectorParameterViewModel { Key = parameters[i].Key, DisplayName = parameters[i].Key, Value = value, Minimum = 0, Maximum = 100, Unit = string.Empty });
            }
            return true;
        }
        catch (DllNotFoundException)
        {
            return false;
        }
    }
}
