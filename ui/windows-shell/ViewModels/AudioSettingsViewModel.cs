using System.Collections.ObjectModel;
using Sdr.WindowsShell.Services;

namespace Sdr.WindowsShell.ViewModels
{
    public sealed class AudioSettingsViewModel
    {
        private readonly AudioRepository _repo = new AudioRepository();

        public ObservableCollection<AudioDeviceViewModel> OutputDevices { get; } = new();

        public void Refresh()
        {
            OutputDevices.Clear();
            foreach (var item in _repo.GetOutputDevices())
            {
                OutputDevices.Add(item);
            }
        }
    }
}
