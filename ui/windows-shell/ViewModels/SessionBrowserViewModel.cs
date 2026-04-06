using System.Collections.ObjectModel;

namespace Sdr.WindowsShell.ViewModels;

public sealed class SessionBrowserViewModel
{
    public ObservableCollection<SessionViewModel> Sessions { get; } = new();
    public ObservableCollection<DetectionViewModel> SelectedSessionDetections { get; } = new();
    public string SelectedSessionId { get; set; } = string.Empty;
}
