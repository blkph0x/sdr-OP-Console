using System.Collections.ObjectModel;

namespace Sdr.WindowsShell.ViewModels;

public sealed class DetectorGraphViewModel
{
    public string Name { get; set; } = string.Empty;
    public ObservableCollection<DetectorPresetViewModel> Nodes { get; } = new();
}
