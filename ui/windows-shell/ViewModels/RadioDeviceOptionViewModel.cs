namespace Sdr.WindowsShell.ViewModels;

public sealed class RadioDeviceOptionViewModel
{
    public string DeviceId { get; set; } = string.Empty;
    public string Backend { get; set; } = string.Empty;
    public string DisplayName { get; set; } = string.Empty;
    public bool IsAvailable { get; set; }
    public bool IsDetected { get; set; }
    public bool IsFallback { get; set; }
    public string AvailabilityDetail { get; set; } = string.Empty;

    public override string ToString() => DisplayName;
}
