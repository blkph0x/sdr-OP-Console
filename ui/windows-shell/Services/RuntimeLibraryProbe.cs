using System;
using System.Collections.Generic;
using System.IO;
using System.Runtime.InteropServices;

namespace Sdr.WindowsShell.Services;

internal static class RuntimeLibraryProbe
{
    private static readonly string[] NativeBridgeCandidates = { "sdr_session_bridge.dll", "sdr_session_bridge" };
    private static readonly string[] RtlCandidates = { "rtlsdr.dll", "librtlsdr.dll" };
    private static readonly string[] HackrfCandidates = { "hackrf.dll", "libhackrf.dll" };
    private static readonly string[] SoapyCandidates = { "SoapySDR.dll", "soapysdr.dll" };

    public static bool HasRtlRuntime() => HasAnyLibrary(RtlCandidates);
    public static bool HasHackrfRuntime() => HasAnyLibrary(HackrfCandidates);
    public static bool HasSoapyRuntime() => HasAnyLibrary(SoapyCandidates);

    public static bool HasNativeSessionBridgeRuntime() => HasAnyLibrary(NativeBridgeCandidates);

    public static string GetNativeSessionBridgeStatus()
    {
        foreach (var name in NativeBridgeCandidates)
        {
            if (!TryLoadLibrary(name, out var handle))
            {
                continue;
            }

            try
            {
                var hasProbe = NativeLibrary.TryGetExport(handle, "sdr_session_probe_rtl", out _);
                var hasCreate = NativeLibrary.TryGetExport(handle, "sdr_session_create_rtl", out _);
                var hasDestroy = NativeLibrary.TryGetExport(handle, "sdr_session_destroy", out _);
                if (hasProbe && hasCreate && hasDestroy)
                {
                    return "Native session bridge loaded and exports verified.";
                }

                return "Native session bridge found, but one or more required exports are missing.";
            }
            finally
            {
                NativeLibrary.Free(handle);
            }
        }

        return "Native session bridge DLL was not found or could not be loaded.";
    }

    private static bool HasAnyLibrary(IEnumerable<string> names)
    {
        foreach (var name in names)
        {
            if (ExistsInKnownLocations(name))
            {
                return true;
            }

            if (TryLoadLibrary(name, out var handle))
            {
                NativeLibrary.Free(handle);
                return true;
            }
        }

        return false;
    }

    private static bool ExistsInKnownLocations(string name)
    {
        foreach (var directory in EnumerateKnownDirectories())
        {
            if (string.IsNullOrWhiteSpace(directory))
            {
                continue;
            }

            try
            {
                var path = Path.Combine(directory, name);
                if (File.Exists(path))
                {
                    return true;
                }
            }
            catch
            {
            }
        }

        return false;
    }

    private static bool TryLoadLibrary(string name, out IntPtr handle)
    {
        try
        {
            return NativeLibrary.TryLoad(name, out handle);
        }
        catch
        {
            handle = IntPtr.Zero;
            return false;
        }
    }

    private static IEnumerable<string> EnumerateKnownDirectories()
    {
        yield return AppContext.BaseDirectory;
        yield return Environment.CurrentDirectory;

        var path = Environment.GetEnvironmentVariable("PATH");
        if (string.IsNullOrWhiteSpace(path))
        {
            yield break;
        }

        foreach (var entry in path.Split(Path.PathSeparator, StringSplitOptions.RemoveEmptyEntries))
        {
            yield return entry.Trim();
        }
    }
}
