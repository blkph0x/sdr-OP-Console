namespace Sdr.WindowsShell.ViewModels;

public sealed class PluginViewModel
{
    public string PluginId { get; init; } = string.Empty;
    public string DisplayName { get; init; } = string.Empty;
    public string Vendor { get; init; } = string.Empty;
    public string Version { get; init; } = string.Empty;
    public bool Loaded { get; init; }
}
