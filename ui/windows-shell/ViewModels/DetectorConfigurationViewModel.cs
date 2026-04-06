using System.Collections.ObjectModel;

namespace Sdr.WindowsShell.ViewModels;

public sealed class DetectorParameterViewModel
{
    public string Key { get; init; } = string.Empty;
    public string DisplayName { get; init; } = string.Empty;
    public double Value { get; set; }
    public double Minimum { get; init; }
    public double Maximum { get; init; }
    public string Unit { get; init; } = string.Empty;
}

public sealed class DetectorConfigurationViewModel
{
    public string DetectorId { get; init; } = string.Empty;
    public string DisplayName { get; init; } = string.Empty;
    public bool Enabled { get; set; }
    public ObservableCollection<DetectorParameterViewModel> Parameters { get; } = new();
}
