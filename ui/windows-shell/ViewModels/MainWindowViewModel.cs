using System.Collections.ObjectModel;
using System.ComponentModel;
using System.Runtime.CompilerServices;
using System.Windows.Input;
using Sdr.WindowsShell.ViewModels;

namespace Sdr.WindowsShell.ViewModels;

public sealed class MainWindowViewModel : INotifyPropertyChanged
{
    private string _spectrumText = string.Empty;
    private string _waterfallText = string.Empty;
    private bool _isMonitoring;
    private RadioDeviceOptionViewModel? _selectedDevice;
    private string _deviceStatus = string.Empty;
    private double _requestedCenterFrequencyHz;
    private double _requestedSampleRateSps;
    private double _requestedBandwidthHz;
    private bool _autoMonitorNumberStations = true;
    private bool _recordRawIq = true;
    private bool _enableScientificCaptureValidation = true;
    private bool _enableUnknownSignalLab = true;
    private string _uiStatusSummary = string.Empty;
    private ScanPresetViewModel? _selectedScanPreset;
    private CaptureProfileViewModel? _selectedCaptureProfile;
    private DemodulationProfileViewModel? _selectedDemodulationProfile;
    private NumberStationViewModel? _selectedNumberStation;
    private AudioDeviceViewModel? _selectedAudioDevice;
    private string _audioStatus = "Audio routing not started.";
    private bool _isScanPaused;
    private double _spectrumStartFrequencyHz;
    private double _spectrumStopFrequencyHz;
    private double _spectrumPeakFrequencyHz;
    private float _spectrumPeakPowerDb;

    public LiveSessionViewModel LiveSession { get; set; } = new();
    public DetectorGraphViewModel DetectorGraph { get; set; } = new();
    public ReportDashboardViewModel Dashboard { get; set; } = new();

    public string SpectrumText
    {
        get => _spectrumText;
        set { _spectrumText = value; OnPropertyChanged(); }
    }

    public string WaterfallText
    {
        get => _waterfallText;
        set { _waterfallText = value; OnPropertyChanged(); }
    }

    public bool IsMonitoring
    {
        get => _isMonitoring;
        set { _isMonitoring = value; OnPropertyChanged(); }
    }

    public ObservableCollection<string> ActivityLog { get; } = new();
    public ObservableCollection<string> Diagnostics { get; } = new();
    public ObservableCollection<RadioDeviceOptionViewModel> AvailableDevices { get; } = new();
    public ObservableCollection<ScanPresetViewModel> ScanPresets { get; } = new();
    public ObservableCollection<CaptureProfileViewModel> CaptureProfiles { get; } = new();
    public ObservableCollection<DemodulationProfileViewModel> DemodulationProfiles { get; } = new();
    public ObservableCollection<NumberStationViewModel> NumberStations { get; } = new();
    public ObservableCollection<AudioDeviceViewModel> AudioOutputDevices { get; } = new();

    public RadioDeviceOptionViewModel? SelectedDevice
    {
        get => _selectedDevice;
        set { _selectedDevice = value; OnPropertyChanged(); }
    }

    public string DeviceStatus
    {
        get => _deviceStatus;
        set { _deviceStatus = value; OnPropertyChanged(); }
    }

    public double RequestedCenterFrequencyHz
    {
        get => _requestedCenterFrequencyHz;
        set { _requestedCenterFrequencyHz = value; OnPropertyChanged(); }
    }

    public double RequestedSampleRateSps
    {
        get => _requestedSampleRateSps;
        set { _requestedSampleRateSps = value; OnPropertyChanged(); }
    }

    public double RequestedBandwidthHz
    {
        get => _requestedBandwidthHz;
        set { _requestedBandwidthHz = value; OnPropertyChanged(); }
    }

    public bool AutoMonitorNumberStations
    {
        get => _autoMonitorNumberStations;
        set { _autoMonitorNumberStations = value; OnPropertyChanged(); }
    }

    public bool RecordRawIq
    {
        get => _recordRawIq;
        set { _recordRawIq = value; OnPropertyChanged(); }
    }

    public bool EnableScientificCaptureValidation
    {
        get => _enableScientificCaptureValidation;
        set { _enableScientificCaptureValidation = value; OnPropertyChanged(); }
    }

    public bool EnableUnknownSignalLab
    {
        get => _enableUnknownSignalLab;
        set { _enableUnknownSignalLab = value; OnPropertyChanged(); }
    }

    public string UiStatusSummary
    {
        get => _uiStatusSummary;
        set { _uiStatusSummary = value; OnPropertyChanged(); }
    }

    public ScanPresetViewModel? SelectedScanPreset
    {
        get => _selectedScanPreset;
        set { _selectedScanPreset = value; OnPropertyChanged(); }
    }

    public CaptureProfileViewModel? SelectedCaptureProfile
    {
        get => _selectedCaptureProfile;
        set { _selectedCaptureProfile = value; OnPropertyChanged(); }
    }

    public DemodulationProfileViewModel? SelectedDemodulationProfile
    {
        get => _selectedDemodulationProfile;
        set { _selectedDemodulationProfile = value; OnPropertyChanged(); }
    }

    public NumberStationViewModel? SelectedNumberStation
    {
        get => _selectedNumberStation;
        set { _selectedNumberStation = value; OnPropertyChanged(); }
    }

    public AudioDeviceViewModel? SelectedAudioDevice
    {
        get => _selectedAudioDevice;
        set { _selectedAudioDevice = value; OnPropertyChanged(); }
    }

    public string AudioStatus
    {
        get => _audioStatus;
        set { _audioStatus = value; OnPropertyChanged(); }
    }

    public bool IsScanPaused
    {
        get => _isScanPaused;
        set { _isScanPaused = value; OnPropertyChanged(); }
    }

    public double SpectrumStartFrequencyHz
    {
        get => _spectrumStartFrequencyHz;
        set { _spectrumStartFrequencyHz = value; OnPropertyChanged(); }
    }

    public double SpectrumStopFrequencyHz
    {
        get => _spectrumStopFrequencyHz;
        set { _spectrumStopFrequencyHz = value; OnPropertyChanged(); }
    }

    public double SpectrumPeakFrequencyHz
    {
        get => _spectrumPeakFrequencyHz;
        set { _spectrumPeakFrequencyHz = value; OnPropertyChanged(); }
    }

    public float SpectrumPeakPowerDb
    {
        get => _spectrumPeakPowerDb;
        set { _spectrumPeakPowerDb = value; OnPropertyChanged(); }
    }

    public ICommand? StartMonitoringCommand { get; set; }
    public ICommand? StopMonitoringCommand { get; set; }
    public ICommand? StepScanCommand { get; set; }
    public ICommand? AddDetectorNodeCommand { get; set; }
    public ICommand? RemoveLastDetectorNodeCommand { get; set; }
    public ICommand? SaveGraphCommand { get; set; }
    public ICommand? LoadGraphCommand { get; set; }
    public ICommand? AddAnnotationCommand { get; set; }
    public ICommand? SaveAnnotationsCommand { get; set; }
    public ICommand? LoadAnnotationsCommand { get; set; }
    public ICommand? RefreshDashboardCommand { get; set; }
    public ICommand? ExportReportCommand { get; set; }
    public ICommand? RefreshDevicesCommand { get; set; }
    public ICommand? ApplyDeviceSettingsCommand { get; set; }
    public ICommand? ApplyScanPresetCommand { get; set; }
    public ICommand? AddSelectedStationToPlanCommand { get; set; }
    public ICommand? ApplyCaptureProfileCommand { get; set; }
    public ICommand? RefreshAudioDevicesCommand { get; set; }
    public ICommand? PauseScanCommand { get; set; }
    public ICommand? ResumeScanCommand { get; set; }
    public ICommand? TuneNowCommand { get; set; }

    public event PropertyChangedEventHandler? PropertyChanged;

    private void OnPropertyChanged([CallerMemberName] string? name = null)
        => PropertyChanged?.Invoke(this, new PropertyChangedEventArgs(name));
}

public sealed class ScanPresetViewModel
{
    public string Name { get; set; } = string.Empty;
    public string Description { get; set; } = string.Empty;
    public double StartHz { get; set; }
    public double StopHz { get; set; }
    public double StepHz { get; set; }
    public ulong DwellFrames { get; set; }

    public override string ToString() => Name;
}

public sealed class CaptureProfileViewModel
{
    public string Name { get; set; } = string.Empty;
    public string TapPoint { get; set; } = string.Empty;
    public bool RequiresRawIq { get; set; }
    public bool AllowFiltering { get; set; }
    public string Description { get; set; } = string.Empty;

    public override string ToString() => Name;
}

public sealed class DemodulationProfileViewModel
{
    public string Name { get; set; } = string.Empty;
    public string Family { get; set; } = string.Empty;
    public string RecommendedCapture { get; set; } = string.Empty;
    public string Notes { get; set; } = string.Empty;

    public override string ToString() => Name;
}

public sealed class NumberStationViewModel
{
    public string Name { get; set; } = string.Empty;
    public string Mode { get; set; } = string.Empty;
    public double FrequencyHz { get; set; }
    public string ScheduleUtc { get; set; } = string.Empty;
    public string Notes { get; set; } = string.Empty;
    public bool Enabled { get; set; }
}
