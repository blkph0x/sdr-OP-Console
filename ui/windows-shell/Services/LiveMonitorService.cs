using Sdr.WindowsShell.ViewModels;

namespace Sdr.WindowsShell.Services;

public sealed class LiveMonitorService
{
    private readonly SessionControlRepository _sessionRepository;
    private readonly TrunkingBridgeRepository _trunkingBridgeRepository;

    public LiveMonitorService(SessionControlRepository sessionRepository, TrunkingBridgeRepository? trunkingBridgeRepository = null)
    {
        _sessionRepository = sessionRepository;
        _trunkingBridgeRepository = trunkingBridgeRepository ?? new TrunkingBridgeRepository();
    }

    public bool Refresh(LiveSessionViewModel viewModel)
    {
        var packet = _sessionRepository.ReadPacket();
        if (packet is null)
        {
            return false;
        }

        viewModel.LastPacket = packet;
        viewModel.Snapshot = _sessionRepository.GetSnapshot();
        viewModel.Spectrum = _sessionRepository.GetLatestSpectrum();
        viewModel.ActiveDetectorPreset = _sessionRepository.GetActiveDetectorPreset();
        viewModel.DetectionSummary = _sessionRepository.GetLatestDetectionSummary();
        viewModel.ActiveThresholdTrace = viewModel.ActiveDetectorPreset is null ? null : _sessionRepository.GetLatestThresholdTrace(viewModel.ActiveDetectorPreset.DetectorId.Replace("_", "-"));
        viewModel.WaterfallRows.Clear();
        foreach (var row in _sessionRepository.GetWaterfall())
        {
            viewModel.WaterfallRows.Add(row);
        }
        viewModel.LiveEvents.Clear();
        foreach (var evt in _sessionRepository.GetLatestDetectionEvents())
        {
            viewModel.LiveEvents.Add(evt);
        }
        viewModel.MarkerOverlays.Clear();
        foreach (var marker in _sessionRepository.GetLatestMarkerOverlays())
        {
            viewModel.MarkerOverlays.Add(marker);
        }
        viewModel.EventHistory.Clear();
        foreach (var evt in _sessionRepository.GetEventHistory())
        {
            viewModel.EventHistory.Add(evt);
        }
        viewModel.Annotations.Clear();
        foreach (var annotation in _sessionRepository.GetAnnotations())
        {
            viewModel.Annotations.Add(annotation);
        }
        viewModel.TrunkingSystem = _sessionRepository.GetLatestTrunkingSystem();
        viewModel.TrunkingFollowStatus = _sessionRepository.GetTrunkingFollowStatus();
        viewModel.TrunkingGrants.Clear();
        foreach (var grant in _sessionRepository.GetLatestTrunkingGrants())
        {
            viewModel.TrunkingGrants.Add(grant);
        }
        viewModel.TalkgroupActivity.Clear();
        foreach (var talkgroup in _sessionRepository.GetTalkgroupActivity())
        {
            viewModel.TalkgroupActivity.Add(talkgroup);
        }
        viewModel.TrunkingBridgeSystems.Clear();
        foreach (var summary in _trunkingBridgeRepository.GetSystemSummaries())
        {
            viewModel.TrunkingBridgeSystems.Add(summary);
        }
        viewModel.TrunkingBridgeActivity.Clear();
        foreach (var row in _trunkingBridgeRepository.GetTalkgroupActivity())
        {
            viewModel.TrunkingBridgeActivity.Add(row);
        }
        viewModel.TrunkingBridgeRadioActivity.Clear();
        foreach (var row in _trunkingBridgeRepository.GetRadioActivity())
        {
            viewModel.TrunkingBridgeRadioActivity.Add(row);
        }
        viewModel.TrunkingBridgeFollowTransitions.Clear();
        foreach (var row in _trunkingBridgeRepository.GetFollowTransitions())
        {
            viewModel.TrunkingBridgeFollowTransitions.Add(row);
        }
        return true;
    }
}
