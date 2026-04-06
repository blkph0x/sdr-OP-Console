using System.Collections.ObjectModel;

namespace Sdr.WindowsShell.ViewModels;

public sealed class DetectorPresetViewModel
{
    public string Name { get; set; } = string.Empty;
    public string DetectorId { get; set; } = string.Empty;
    public bool Enabled { get; set; } = true;
    public ObservableCollection<DetectorParameterViewModel> Parameters { get; } = new();
}
