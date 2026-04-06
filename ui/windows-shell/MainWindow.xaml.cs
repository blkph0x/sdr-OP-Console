using System;
using System.Collections.Generic;
using System.IO;
using System.Linq;
using System.Windows;
using System.Windows.Threading;
using Sdr.WindowsShell.Services;
using Sdr.WindowsShell.ViewModels;

namespace Sdr.WindowsShell;

public partial class MainWindow : Window
{
    private readonly SessionControlRepository _sessions = new();
    private readonly LiveMonitorService _monitor;
    private readonly DetectorGraphRepository _graphRepository = new();
    private readonly AnalyticsRepository _analytics = new();
    private readonly ReportExportService _reportExport = new();
    private readonly AudioRepository _audioRepository = new();
    private readonly DispatcherTimer _refreshTimer;
    private readonly MainWindowViewModel _shell;
    private readonly string _graphPath = Path.Combine(AppContext.BaseDirectory, "live_detector_graph.txt");
    private readonly string _annotationPath = Path.Combine(AppContext.BaseDirectory, "session_annotations.tsv");
    private readonly string _sqlitePath = Path.Combine(AppContext.BaseDirectory, "sdr_sessions.db");
    private readonly string _reportPath = Path.Combine(AppContext.BaseDirectory, "dashboard_report.md");

    public MainWindow()
    {
        InitializeComponent();

        var detectedDevice = _sessions.ChooseBestDevice();
        var liveSession = new LiveSessionViewModel
        {
            DeviceId = detectedDevice.DeviceId,
            CenterFrequencyHz = detectedDevice.Backend == "hackrf" ? 433_920_000 : 100_000_000,
            SampleRateSps = detectedDevice.Backend == "hackrf" ? 10_000_000 : 2_048_000,
            BandwidthHz = detectedDevice.Backend == "hackrf" ? 8_000_000 : 2_000_000,
        };

        var graph = new DetectorGraphViewModel { Name = "Live Detection Graph" };
        graph.Nodes.Add(new DetectorPresetViewModel { Name = "Threshold", DetectorId = "fixed-threshold", Enabled = true });
        graph.Nodes.Add(new DetectorPresetViewModel { Name = "CA-CFAR", DetectorId = "ca-cfar", Enabled = true });

        _shell = new MainWindowViewModel { LiveSession = liveSession, DetectorGraph = graph, Dashboard = new ReportDashboardViewModel() };
        SeedOperatorOptions();
        RefreshAudioDevices();
        RefreshAvailableDevices(detectedDevice);
        PopulateDiagnostics();
        UpdateUiStatusSummary();

        _monitor = new LiveMonitorService(_sessions);
        _refreshTimer = new DispatcherTimer { Interval = TimeSpan.FromMilliseconds(75) };
        _refreshTimer.Tick += (_, _) => RefreshLiveUi();

        _shell.StartMonitoringCommand = new DelegateCommand(StartMonitoring, () => !_shell.IsMonitoring);
        _shell.StopMonitoringCommand = new DelegateCommand(StopMonitoring, () => _shell.IsMonitoring);
        _shell.StepScanCommand = new DelegateCommand(StepScan);
        _shell.AddDetectorNodeCommand = new DelegateCommand(AddDetectorNode);
        _shell.RemoveLastDetectorNodeCommand = new DelegateCommand(RemoveLastDetectorNode, () => _shell.DetectorGraph.Nodes.Count > 0);
        _shell.SaveGraphCommand = new DelegateCommand(SaveGraph);
        _shell.LoadGraphCommand = new DelegateCommand(LoadGraph);
        _shell.AddAnnotationCommand = new DelegateCommand(AddAnnotation);
        _shell.SaveAnnotationsCommand = new DelegateCommand(SaveAnnotations);
        _shell.LoadAnnotationsCommand = new DelegateCommand(LoadAnnotations);
        _shell.RefreshDashboardCommand = new DelegateCommand(RefreshDashboard);
        _shell.ExportReportCommand = new DelegateCommand(ExportReport);
        _shell.RefreshDevicesCommand = new DelegateCommand(RefreshDevices);
        _shell.ApplyDeviceSettingsCommand = new DelegateCommand(ApplyDeviceSettings);
        _shell.ApplyScanPresetCommand = new DelegateCommand(ApplySelectedScanPreset);
        _shell.AddSelectedStationToPlanCommand = new DelegateCommand(AddSelectedStationToPlan);
        _shell.ApplyCaptureProfileCommand = new DelegateCommand(ApplyCaptureProfile);
        _shell.RefreshAudioDevicesCommand = new DelegateCommand(RefreshAudioDevices);
        _shell.PauseScanCommand = new DelegateCommand(PauseScan);
        _shell.ResumeScanCommand = new DelegateCommand(ResumeScan);
        _shell.TuneNowCommand = new DelegateCommand(TuneNow);

        DataContext = _shell;
        StartMonitoring();
        RefreshDashboard();
    }

    private void SeedOperatorOptions()
    {
        _shell.RequestedCenterFrequencyHz = _shell.LiveSession.CenterFrequencyHz;
        _shell.RequestedSampleRateSps = _shell.LiveSession.SampleRateSps;
        _shell.RequestedBandwidthHz = _shell.LiveSession.BandwidthHz;

        _shell.ScanPresets.Add(new ScanPresetViewModel
        {
            Name = "Wide FM Broadcast",
            Description = "Simple scan around local FM broadcast allocations.",
            StartHz = 88_000_000,
            StopHz = 108_000_000,
            StepHz = 200_000,
            DwellFrames = 2,
        });
        _shell.ScanPresets.Add(new ScanPresetViewModel
        {
            Name = "70 cm Amateur",
            Description = "Useful for HackRF or other wideband front ends around 433 MHz.",
            StartHz = 430_000_000,
            StopHz = 440_000_000,
            StepHz = 25_000,
            DwellFrames = 3,
        });
        _shell.ScanPresets.Add(new ScanPresetViewModel
        {
            Name = "HF Number Stations",
            Description = "Shortwave watchlist with slower dwell for voice and digital stations.",
            StartHz = 3_000_000,
            StopHz = 20_000_000,
            StepHz = 5_000,
            DwellFrames = 8,
        });
        _shell.SelectedScanPreset = _shell.ScanPresets.FirstOrDefault();

        _shell.CaptureProfiles.Add(new CaptureProfileViewModel
        {
            Name = "Raw IQ Archive",
            TapPoint = "RF input / raw complex samples",
            RequiresRawIq = true,
            AllowFiltering = false,
            Description = "For replay, reverse engineering, and unknown signals. No filtering on the archive branch.",
        });
        _shell.CaptureProfiles.Add(new CaptureProfileViewModel
        {
            Name = "Channelized IQ",
            TapPoint = "Post-tune, pre-demod complex stream",
            RequiresRawIq = true,
            AllowFiltering = true,
            Description = "For decoder verification when tuned bandwidth is known but audio is not enough.",
        });
        _shell.CaptureProfiles.Add(new CaptureProfileViewModel
        {
            Name = "Demod Audio",
            TapPoint = "Post-demod audio",
            RequiresRawIq = false,
            AllowFiltering = true,
            Description = "For operator review and narrow recordings when protocol reconstruction is not required.",
        });
        _shell.SelectedCaptureProfile = _shell.CaptureProfiles.FirstOrDefault();

        _shell.DemodulationProfiles.Add(new DemodulationProfileViewModel
        {
            Name = "AM / NFM voice",
            Family = "Voice",
            RecommendedCapture = "Channelized IQ or Demod Audio",
            Notes = "De-emphasis and comfort filtering may be used on the listening path, but keep a clean branch for archival work.",
        });
        _shell.DemodulationProfiles.Add(new DemodulationProfileViewModel
        {
            Name = "SSB / CW assist",
            Family = "Weak signal voice and tone",
            RecommendedCapture = "Raw IQ or Channelized IQ",
            Notes = "Keep phase information intact. Avoid irreversible audio-only capture when later measurement is needed.",
        });
        _shell.DemodulationProfiles.Add(new DemodulationProfileViewModel
        {
            Name = "FSK / packet / telemetry",
            Family = "Data",
            RecommendedCapture = "Raw IQ",
            Notes = "No AGC, de-emphasis, or operator comfort filters on the scientific branch.",
        });
        _shell.DemodulationProfiles.Add(new DemodulationProfileViewModel
        {
            Name = "Weather image / APT style",
            Family = "Image",
            RecommendedCapture = "Raw IQ or Channelized IQ",
            Notes = "Preserve timing and line-sync information before enhancement.",
        });
        _shell.SelectedDemodulationProfile = _shell.DemodulationProfiles.FirstOrDefault();

        foreach (var station in BuildSeedStations())
        {
            _shell.NumberStations.Add(station);
        }
        _shell.SelectedNumberStation = _shell.NumberStations.FirstOrDefault();
    }

    private static IEnumerable<NumberStationViewModel> BuildSeedStations()
    {
        yield return new NumberStationViewModel { Name = "E11", Mode = "Voice", FrequencyHz = 8_462_000, ScheduleUtc = "Tue/Fri seasonal", Notes = "English voice format; public monitoring schedule varies by season.", Enabled = true };
        yield return new NumberStationViewModel { Name = "HM01", Mode = "Digital/Voice", FrequencyHz = 11_635_000, ScheduleUtc = "Daily, rotating half-hour windows", Notes = "Cuban hybrid digital/voice family.", Enabled = true };
        yield return new NumberStationViewModel { Name = "V07", Mode = "Voice", FrequencyHz = 12_017_000, ScheduleUtc = "Intermittent", Notes = "Voice family, keep wider HF scan plan available.", Enabled = false };
        yield return new NumberStationViewModel { Name = "S28 Buzzer", Mode = "Marker", FrequencyHz = 4_625_000, ScheduleUtc = "Continuous", Notes = "Monitor with raw IQ option for event capture.", Enabled = true };
        yield return new NumberStationViewModel { Name = "S30 Pip", Mode = "Marker", FrequencyHz = 5_448_000, ScheduleUtc = "Day/night channels", Notes = "Track the alternate 3756 kHz schedule as needed.", Enabled = true };
    }

    private void RefreshAvailableDevices(RadioDeviceOptionViewModel preferredDevice)
    {
        _shell.AvailableDevices.Clear();
        foreach (var device in _sessions.DiscoverPreferredDevices())
        {
            _shell.AvailableDevices.Add(device);
        }

        _shell.SelectedDevice = _shell.AvailableDevices.FirstOrDefault(device => device.Backend == preferredDevice.Backend && device.IsAvailable)
            ?? _shell.AvailableDevices.FirstOrDefault(device => device.IsFallback)
            ?? _shell.AvailableDevices.FirstOrDefault();

        _shell.DeviceStatus = _shell.SelectedDevice is null
            ? "No radio device options available"
            : _shell.SelectedDevice.IsFallback
                ? "No live radio detected; simulation device selected"
                : $"Auto-selected {_shell.SelectedDevice.DisplayName}. {_shell.SelectedDevice.AvailabilityDetail}";
    }

    private void RefreshDevices()
    {
        var preferred = _shell.SelectedDevice ?? _sessions.ChooseBestDevice();
        RefreshAvailableDevices(preferred);
        PopulateDiagnostics();
        RefreshAudioDevices();
        UpdateUiStatusSummary();
        _shell.ActivityLog.Add("Refreshed device inventory and updated device status.");
    }

    private void RefreshAudioDevices()
    {
        _shell.AudioOutputDevices.Clear();
        try
        {
            foreach (var device in _audioRepository.GetOutputDevices())
            {
                _shell.AudioOutputDevices.Add(device);
            }
            _shell.SelectedAudioDevice = _shell.AudioOutputDevices.FirstOrDefault(d => d.IsDefault) ?? _shell.AudioOutputDevices.FirstOrDefault();
            _shell.AudioStatus = _shell.SelectedAudioDevice is null
                ? "No audio output devices detected by the native audio bridge."
                : $"Selected audio output: {_shell.SelectedAudioDevice.Name}. Live demod playback will follow the current demodulation profile when monitoring is active.";
            if (_shell.IsMonitoring && _shell.SelectedAudioDevice is not null)
            {
                _sessions.ConfigureAudioOutput(_shell.SelectedAudioDevice.Id, _shell.SelectedDemodulationProfile?.Name);
            }
        }
        catch (Exception ex)
        {
            _shell.AudioStatus = $"Audio device enumeration failed: {ex.Message}";
        }
    }


    private void PopulateDiagnostics()
    {
        _shell.Diagnostics.Clear();
        foreach (var line in _sessions.GetDiagnostics())
        {
            _shell.Diagnostics.Add(line);
        }
    }

    protected override void OnClosed(EventArgs e)
    {
        _refreshTimer.Stop();
        _sessions.Dispose();
        base.OnClosed(e);
    }

    private void StartMonitoring()
    {
        if (!_sessions.IsAttached)
        {
            var selectedDevice = _shell.SelectedDevice ?? _sessions.ChooseBestDevice();
            _shell.LiveSession.DeviceId = selectedDevice.DeviceId;
            _shell.LiveSession.CenterFrequencyHz = _shell.RequestedCenterFrequencyHz;
            _shell.LiveSession.SampleRateSps = _shell.RequestedSampleRateSps;
            _shell.LiveSession.BandwidthHz = _shell.RequestedBandwidthHz;

            if (!_sessions.TryCreatePreferredSession(selectedDevice, _shell.LiveSession.CenterFrequencyHz, _shell.LiveSession.SampleRateSps, _shell.LiveSession.BandwidthHz, 262144))
            {
                var fallback = _sessions.DiscoverPreferredDevices().First(device => device.IsFallback);
                _shell.ActivityLog.Add($"Unable to open {selectedDevice.DisplayName}; falling back to simulation device.");
                _shell.LiveSession.DeviceId = fallback.DeviceId;
                _shell.LiveSession.CenterFrequencyHz = 100_000_000;
                _shell.LiveSession.SampleRateSps = 2_048_000;
                _shell.LiveSession.BandwidthHz = 2_000_000;
                _sessions.TryCreatePreferredSession(fallback, _shell.LiveSession.CenterFrequencyHz, _shell.LiveSession.SampleRateSps, _shell.LiveSession.BandwidthHz, 262144);
                RefreshAvailableDevices(fallback);
            }
            else
            {
                _shell.ActivityLog.Add($"Opened {selectedDevice.DisplayName} using {selectedDevice.Backend} backend.");
                _shell.DeviceStatus = selectedDevice.IsFallback ? "Simulation device active" : $"Live device active: {selectedDevice.DisplayName}. {selectedDevice.AvailabilityDetail}";
                PopulateDiagnostics();
            }

            RebuildScanPlan();
            if (_shell.LiveSession.CenterFrequencyHz >= 88_000_000 && _shell.LiveSession.CenterFrequencyHz <= 108_000_000)
            {
                var wfm = _shell.DemodulationProfiles.FirstOrDefault(p => p.Name.Contains("Wide FM", StringComparison.OrdinalIgnoreCase));
                if (wfm is not null && (_shell.SelectedDemodulationProfile is null || !_shell.SelectedDemodulationProfile.Name.Contains("Wide FM", StringComparison.OrdinalIgnoreCase)))
                {
                    _shell.SelectedDemodulationProfile = wfm;
                    _shell.ActivityLog.Add("Auto-selected Wide FM Broadcast demodulation for the FM broadcast band.");
                }
            }
            if (_shell.SelectedAudioDevice is not null)
            {
                _sessions.ConfigureAudioOutput(_shell.SelectedAudioDevice.Id, _shell.SelectedDemodulationProfile?.Name);
                _shell.ActivityLog.Add($"Configured live audio output: {_shell.SelectedAudioDevice.Name} using {_shell.SelectedDemodulationProfile?.Name ?? "no demod"} profile.");
            }
        }

        _sessions.Start();
        _shell.IsMonitoring = true;
        SaveGraph();
        _sessions.ApplyDetectorGraphFile(_graphPath);
        _refreshTimer.Start();
        RefreshLiveUi();
        UpdateUiStatusSummary();
    }

    private void StopMonitoring()
    {
        _refreshTimer.Stop();
        _sessions.Stop();
        _shell.IsMonitoring = false;
        UpdateUiStatusSummary();
    }


    private void PauseScan()
    {
        _shell.IsScanPaused = true;
        if (_sessions.IsAttached)
        {
            _sessions.ClearScanPlan();
        }
        _shell.ActivityLog.Add("Scan paused. Manual tuning is now active.");
        UpdateUiStatusSummary();
    }

    private void ResumeScan()
    {
        _shell.IsScanPaused = false;
        RebuildScanPlan();
        _shell.ActivityLog.Add("Scan resumed from the current preset and watchlist.");
        UpdateUiStatusSummary();
    }

    private void TuneNow()
    {
        var targetHz = _shell.RequestedCenterFrequencyHz;
        _shell.LiveSession.CenterFrequencyHz = targetHz;
        if (_sessions.IsAttached)
        {
            _sessions.Retune(targetHz);
        }

        if (targetHz >= 88_000_000 && targetHz <= 108_000_000)
        {
            var wfm = _shell.DemodulationProfiles.FirstOrDefault(p => p.Name.Contains("Wide FM", StringComparison.OrdinalIgnoreCase));
            if (wfm is not null) _shell.SelectedDemodulationProfile = wfm;
        }

        if (_shell.SelectedAudioDevice is not null)
        {
            _sessions.ConfigureAudioOutput(_shell.SelectedAudioDevice.Id, _shell.SelectedDemodulationProfile?.Name);
        }

        _shell.ActivityLog.Add($"Manual tune applied: {targetHz:F0} Hz. Demod: {_shell.SelectedDemodulationProfile?.Name ?? "not selected"}.");
        UpdateUiStatusSummary();
    }

    private void ApplyDeviceSettings()
    {
        var wasMonitoring = _shell.IsMonitoring;
        if (_sessions.IsAttached)
        {
            _sessions.Stop();
            _sessions.Destroy();
        }

        _shell.LiveSession.CenterFrequencyHz = _shell.RequestedCenterFrequencyHz;
        _shell.LiveSession.SampleRateSps = _shell.RequestedSampleRateSps;
        _shell.LiveSession.BandwidthHz = _shell.RequestedBandwidthHz;
        _shell.ActivityLog.Add($"Applied tuning profile: center {_shell.RequestedCenterFrequencyHz:F0} Hz, sample rate {_shell.RequestedSampleRateSps:F0} sps, bandwidth {_shell.RequestedBandwidthHz:F0} Hz.");

        if (wasMonitoring)
        {
            StartMonitoring();
        }
        else
        {
            UpdateUiStatusSummary();
        }
    }

    private void ApplySelectedScanPreset()
    {
        _shell.IsScanPaused = false;
        RebuildScanPlan();
        _shell.ActivityLog.Add($"Applied scan preset: {_shell.SelectedScanPreset?.Name ?? "custom"}.");
        UpdateUiStatusSummary();
    }

    private void AddSelectedStationToPlan()
    {
        _shell.IsScanPaused = false;
        var station = _shell.SelectedNumberStation;
        if (station is null)
        {
            return;
        }

        _shell.LiveSession.CenterFrequencyHz = station.FrequencyHz;
        _shell.RequestedCenterFrequencyHz = station.FrequencyHz;
        _shell.LiveSession.ScanPlan.Add(new ScanTargetViewModel { CenterFrequencyHz = station.FrequencyHz, DwellFrames = 8 });
        if (_sessions.IsAttached)
        {
            _sessions.AddScanRange(station.FrequencyHz, station.FrequencyHz, 1, 8);
        }
        _shell.ActivityLog.Add($"Added {station.Name} at {station.FrequencyHz:F0} Hz to the active scan plan.");
        UpdateUiStatusSummary();
    }

    private void ApplyCaptureProfile()
    {
        var capture = _shell.SelectedCaptureProfile;
        var demod = _shell.SelectedDemodulationProfile;
        if (capture is null || demod is null)
        {
            return;
        }

        if (capture.RequiresRawIq)
        {
            _shell.RecordRawIq = true;
        }

        if (capture.RequiresRawIq && !capture.AllowFiltering && demod.Family == "Data")
        {
            _shell.ActivityLog.Add("Scientific capture policy: raw IQ path selected; disable AGC/de-emphasis/audio filtering on the archive branch.");
        }
        else
        {
            _shell.ActivityLog.Add($"Applied capture profile '{capture.Name}' for demod family '{demod.Name}'.");
        }

        UpdateUiStatusSummary();
    }

    private void RebuildScanPlan()
    {
        _shell.LiveSession.ScanPlan.Clear();
        _sessions.ClearScanPlan();

        var preset = _shell.SelectedScanPreset;
        if (preset is not null)
        {
            var step = Math.Max(1, preset.StepHz);
            for (var hz = preset.StartHz; hz <= preset.StopHz; hz += step)
            {
                _shell.LiveSession.ScanPlan.Add(new ScanTargetViewModel { CenterFrequencyHz = hz, DwellFrames = preset.DwellFrames });
            }

            if (_sessions.IsAttached)
            {
                _sessions.AddScanRange(preset.StartHz, preset.StopHz, preset.StepHz, preset.DwellFrames);
            }
        }

        if (_shell.AutoMonitorNumberStations)
        {
            foreach (var station in _shell.NumberStations.Where(s => s.Enabled))
            {
                _shell.LiveSession.ScanPlan.Add(new ScanTargetViewModel { CenterFrequencyHz = station.FrequencyHz, DwellFrames = 8 });
                if (_sessions.IsAttached)
                {
                    _sessions.AddScanRange(station.FrequencyHz, station.FrequencyHz, 1, 8);
                }
            }
        }
    }

    private void StepScan()
    {
        var target = _sessions.StepScan();
        if (target is not null)
        {
            _shell.LiveSession.CenterFrequencyHz = target.CenterFrequencyHz;
            _shell.RequestedCenterFrequencyHz = target.CenterFrequencyHz;
            _shell.ActivityLog.Add($"Stepped scan to {target.CenterFrequencyHz:F0} Hz");
            RefreshLiveUi();
            UpdateUiStatusSummary();
        }
    }

    private void AddDetectorNode()
    {
        _shell.DetectorGraph.Nodes.Add(new DetectorPresetViewModel { Name = $"Node {_shell.DetectorGraph.Nodes.Count + 1}", DetectorId = "fixed-threshold", Enabled = true });
        _shell.ActivityLog.Add("Added detector node");
    }

    private void RemoveLastDetectorNode()
    {
        if (_shell.DetectorGraph.Nodes.Count == 0) return;
        _shell.DetectorGraph.Nodes.RemoveAt(_shell.DetectorGraph.Nodes.Count - 1);
        _shell.ActivityLog.Add("Removed detector node");
    }

    private void SaveGraph()
    {
        _graphRepository.TrySave(_graphPath, _shell.DetectorGraph);
        _shell.ActivityLog.Add($"Saved detector graph to {_graphPath}");
    }

    private void LoadGraph()
    {
        if (_graphRepository.TryLoad(_graphPath, _shell.DetectorGraph))
        {
            _shell.ActivityLog.Add($"Loaded detector graph from {_graphPath}");
            _sessions.ApplyDetectorGraphFile(_graphPath);
            RefreshLiveUi();
        }
    }

    private void AddAnnotation()
    {
        if (_shell.LiveSession.EventHistory.Count == 0) return;
        var latest = _shell.LiveSession.EventHistory[^1];
        var annotation = new AnnotationViewModel
        {
            Label = "operator-note",
            Note = $"Review {latest.DetectorId} hit",
            FrequencyHz = latest.AbsoluteFrequencyHz,
            FrameIndex = latest.FrameIndex,
            PowerDb = latest.PowerDb,
        };
        if (_sessions.AddAnnotation(annotation))
        {
            _shell.ActivityLog.Add($"Added annotation at {annotation.FrequencyHz:F0} Hz");
            RefreshLiveUi();
        }
    }

    private void SaveAnnotations()
    {
        if (_sessions.SaveAnnotations(_annotationPath)) _shell.ActivityLog.Add($"Saved annotations to {_annotationPath}");
    }

    private void LoadAnnotations()
    {
        if (_sessions.LoadAnnotations(_annotationPath))
        {
            _shell.ActivityLog.Add($"Loaded annotations from {_annotationPath}");
            RefreshLiveUi();
        }
    }

    private void RefreshDashboard()
    {
        _analytics.TryLoadDashboard(_sqlitePath, _shell.Dashboard);
        var sessionId = _shell.Dashboard.Sessions.Count > 0 ? _shell.Dashboard.Sessions[0].SessionId : string.Empty;
        if (!string.IsNullOrWhiteSpace(sessionId)) _analytics.TryLoadSessionTimeline(_sqlitePath, sessionId, _shell.Dashboard);
        _shell.ActivityLog.Add("Dashboard refreshed");
    }

    private void ExportReport()
    {
        var markdown = _reportExport.BuildMarkdown(_shell.Dashboard, _shell.LiveSession);
        _shell.Dashboard.ReportPreview.MarkdownPreview = markdown;
        _reportExport.SaveMarkdown(_reportPath, markdown);
        _shell.ActivityLog.Add($"Saved report to {_reportPath}");
    }

    private void RefreshLiveUi()
    {
        _monitor.Refresh(_shell.LiveSession);
        UpdateSpectrumMetadata();
        UpdateUiStatusSummary();
    }

    private void UpdateSpectrumMetadata()
    {
        var spectrum = _shell.LiveSession.Spectrum;
        if (spectrum is null || spectrum.PowerDb.Count == 0)
        {
            return;
        }

        var spanHz = spectrum.SampleRateSps;
        _shell.SpectrumStartFrequencyHz = spectrum.CenterFrequencyHz - (spanHz / 2.0);
        _shell.SpectrumStopFrequencyHz = spectrum.CenterFrequencyHz + (spanHz / 2.0);

        var peakIndex = 0;
        var peakPower = float.MinValue;
        for (var i = 0; i < spectrum.PowerDb.Count; i++)
        {
            if (spectrum.PowerDb[i] > peakPower)
            {
                peakPower = spectrum.PowerDb[i];
                peakIndex = i;
            }
        }

        _shell.SpectrumPeakPowerDb = peakPower;
        _shell.SpectrumPeakFrequencyHz = _shell.SpectrumStartFrequencyHz + (peakIndex * spectrum.BinWidthHz);
    }

    private void UpdateUiStatusSummary()
    {
        var capture = _shell.SelectedCaptureProfile?.Name ?? "not selected";
        var demod = _shell.SelectedDemodulationProfile?.Name ?? "not selected";
        var planCount = _shell.LiveSession.ScanPlan.Count;
        var monitorText = _shell.IsMonitoring ? "running" : "stopped";
        var scanMode = _shell.IsScanPaused ? "paused for manual tuning" : "ready";
        _shell.UiStatusSummary = $"Session {monitorText}. Device: {_shell.SelectedDevice?.DisplayName ?? _shell.LiveSession.DeviceId}. Capture: {capture}. Demod guidance: {demod}. Scan: {scanMode}. Active scan targets: {planCount}. Raw IQ archive: {(_shell.RecordRawIq ? "enabled" : "disabled")}. Audio: {_shell.SelectedAudioDevice?.Name ?? "not selected"}.";
    }
}
