using System.Windows.Controls;
using Sdr.WindowsShell.ViewModels;

namespace Sdr.WindowsShell
{
    public partial class AudioSettingsControl : UserControl
    {
        public AudioSettingsViewModel ViewModel { get; } = new();

        public AudioSettingsControl()
        {
            InitializeComponent();
            DataContext = ViewModel;
            ViewModel.Refresh();
        }
    }
}
