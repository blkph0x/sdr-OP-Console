using System.Collections.ObjectModel;
using System.Collections.Specialized;
using System.Windows;
using System.Windows.Media;
using Sdr.WindowsShell.ViewModels;

namespace Sdr.WindowsShell.Controls;

public sealed class WaterfallHeatmapControl : FrameworkElement
{
    public static readonly DependencyProperty RowsProperty = DependencyProperty.Register(
        nameof(Rows), typeof(ObservableCollection<WaterfallRowViewModel>), typeof(WaterfallHeatmapControl),
        new FrameworkPropertyMetadata(null, FrameworkPropertyMetadataOptions.AffectsRender, OnRowsChanged));

    public ObservableCollection<WaterfallRowViewModel>? Rows
    {
        get => (ObservableCollection<WaterfallRowViewModel>?)GetValue(RowsProperty);
        set => SetValue(RowsProperty, value);
    }

    private ObservableCollection<WaterfallRowViewModel>? _rowsNotify;

    private static void OnRowsChanged(DependencyObject d, DependencyPropertyChangedEventArgs e)
    {
        if (d is not WaterfallHeatmapControl control) return;
        if (control._rowsNotify is not null)
        {
            control._rowsNotify.CollectionChanged -= control.OnRowsCollectionChanged;
            foreach (var row in control._rowsNotify)
            {
                row.PowerDb.CollectionChanged -= control.OnRowDataChanged;
            }
            control._rowsNotify = null;
        }
        control._rowsNotify = e.NewValue as ObservableCollection<WaterfallRowViewModel>;
        if (control._rowsNotify is not null)
        {
            control._rowsNotify.CollectionChanged += control.OnRowsCollectionChanged;
            foreach (var row in control._rowsNotify)
            {
                row.PowerDb.CollectionChanged += control.OnRowDataChanged;
            }
        }
        control.InvalidateVisual();
    }

    private void OnRowsCollectionChanged(object? sender, NotifyCollectionChangedEventArgs e)
    {
        if (e.OldItems is not null)
        {
            foreach (WaterfallRowViewModel row in e.OldItems) row.PowerDb.CollectionChanged -= OnRowDataChanged;
        }
        if (e.NewItems is not null)
        {
            foreach (WaterfallRowViewModel row in e.NewItems) row.PowerDb.CollectionChanged += OnRowDataChanged;
        }
        InvalidateVisual();
    }

    private void OnRowDataChanged(object? sender, NotifyCollectionChangedEventArgs e) => InvalidateVisual();

    protected override void OnRender(DrawingContext dc)
    {
        base.OnRender(dc);
        dc.DrawRectangle(Brushes.Black, null, new Rect(0, 0, ActualWidth, ActualHeight));
        if (Rows is null || Rows.Count == 0 || ActualWidth <= 0 || ActualHeight <= 0) return;

        var rowHeight = ActualHeight / Rows.Count;
        for (var r = 0; r < Rows.Count; r++)
        {
            var row = Rows[r].PowerDb;
            if (row.Count == 0) continue;
            var cellWidth = ActualWidth / row.Count;
            for (var c = 0; c < row.Count; c++)
            {
                var shade = Normalize(row[c]);
                var brush = new SolidColorBrush(Color.FromRgb((byte)(shade * 255), (byte)(shade * 96), (byte)(255 - shade * 180)));
                dc.DrawRectangle(brush, null, new Rect(c * cellWidth, r * rowHeight, cellWidth + 1, rowHeight + 1));
            }
        }
    }

    private static double Normalize(float value)
    {
        var normalized = (value + 140.0) / 100.0;
        if (normalized < 0) return 0;
        if (normalized > 1) return 1;
        return normalized;
    }
}
