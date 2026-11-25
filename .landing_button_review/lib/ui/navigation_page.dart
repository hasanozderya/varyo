import 'dart:math' as math;
import 'package:flutter/material.dart';
import '../flight_controller.dart';
import '../models/flight_navigation.dart';
import 'widgets/flight_dashboard.dart';
import 'widgets/flight_map_view.dart';
import 'widgets/thermal_view.dart';

String flightDistance(double? metres) =>
    metres == null
        ? '—'
        : metres >= 1000
        ? '${(metres / 1000).toStringAsFixed(1)} km'
        : '${metres.round()} m';

String windDirection(double degrees) {
  const directions = ['K', 'KD', 'D', 'GD', 'G', 'GB', 'B', 'KB'];
  return directions[((degrees + 22.5) ~/ 45) % directions.length];
}

String windText(WindEstimate wind) =>
    wind.speedMps < .3
        ? 'Rüzgâr sakin'
        : 'Rüzgâr ${windDirection(wind.fromDegrees)} ${(wind.speedMps * 3.6).round()} km/sa';

String windConfidenceText(WindEstimate? wind) {
  if (wind == null || wind.confidence < .55) return 'güvenilir değil';
  return wind.confidence >= .8 ? 'yüksek güven' : 'orta güven';
}

class NavigationPage extends StatefulWidget {
  const NavigationPage({
    super.key,
    required this.flight,
    required this.visible,
    this.loadMapTiles = true,
  });
  final FlightController flight;
  final bool visible, loadMapTiles;

  @override
  State<NavigationPage> createState() => _NavigationPageState();
}

class _NavigationPageState extends State<NavigationPage> {
  bool _thermal = false;
  double _radius = 250;
  int _revision = -1, _second = -1;
  ThermalEstimate? _estimate;
  WindEstimate? _wind;
  List<FlightTrackPoint> _recent = const [];
  double? _glide;

  @override
  Widget build(BuildContext context) {
    final flight = widget.flight, ble = flight.ble;
    final now = flight.utcNow;
    final second = now.millisecondsSinceEpoch ~/ 1000;
    if (_revision != flight.navigation.revision || _second != second) {
      _revision = flight.navigation.revision;
      _second = second;
      _recent = flight.navigation.recent(now);
      _estimate = flight.navigation.thermal(now);
      _wind = flight.navigation.wind(now);
      _glide = flight.navigation.glideRatio(now);
    }
    final devicePreview = ble.usableDeviceGps;
    final current =
        flight.gps ?? devicePreview ?? flight.navigation.points.lastOrNull?.fix;
    final live =
        flight.gpsUsable ||
        (!flight.active && devicePreview?.fresh(now) == true);
    final estimate = live && ble.telemetryUsable ? _estimate : null;
    final guidance =
        live &&
                current != null &&
                flight.landingTarget != null &&
                ble.telemetryUsable
            ? landingGuidance(
              current: current,
              target: flight.landingTarget!,
              currentAltitudeM: ble.telemetry!.altitude,
              observedGlideRatio: _glide,
            )
            : null;
    final scheme = Theme.of(context).colorScheme;
    final scene = ClipRRect(
      borderRadius: BorderRadius.circular(16),
      child: Stack(
        children: [
          if (current != null)
            IndexedStack(
              index: _thermal ? 1 : 0,
              children: [
                FlightMapView(
                  points: flight.navigation.points,
                  fix: current,
                  live: live,
                  takeoff: flight.takeoff,
                  takeoffArea: flight.takeoffArea,
                  estimate: estimate,
                  course: flight.course,
                  landingTarget: flight.landingTarget,
                  landingReachability:
                      guidance?.reachability ?? LandingReachability.waiting,
                  visible: widget.visible && !_thermal,
                  loadTiles: widget.loadMapTiles,
                ),
                ThermalView(
                  points: _recent,
                  fix: current,
                  estimate: estimate,
                  live: live,
                  radius: _radius,
                  course: flight.course,
                  now: now,
                ),
              ],
            )
          else
            ColoredBox(
              color: scheme.surfaceContainerLow,
              child: Center(
                child: SingleChildScrollView(
                  child: Padding(
                    padding: const EdgeInsets.all(20),
                    child: Column(
                      mainAxisSize: MainAxisSize.min,
                      children: [
                        Icon(
                          _thermal ? Icons.radar : Icons.map_outlined,
                          size: 44,
                          color: scheme.primary,
                        ),
                        const SizedBox(height: 12),
                        Text(
                          flight.active
                              ? 'GPS konumu bekleniyor'
                              : 'Uçuşa hazır',
                          style: const TextStyle(
                            fontSize: 20,
                            fontWeight: FontWeight.w700,
                          ),
                        ),
                        const SizedBox(height: 6),
                        Text(
                          flight.active
                              ? 'Konum gelince uçuş izi burada oluşacak.'
                              : 'Uçuş ekranından kaydı başlat. Harita ve termik yardımcısı GPS ile açılır.',
                          textAlign: TextAlign.center,
                          style: TextStyle(color: scheme.onSurfaceVariant),
                        ),
                      ],
                    ),
                  ),
                ),
              ),
            ),
          if (_thermal && current != null)
            Positioned(
              right: 8,
              bottom: 8,
              child: Material(
                color: scheme.surface,
                borderRadius: BorderRadius.circular(10),
                child: Row(
                  mainAxisSize: MainAxisSize.min,
                  children: [
                    IconButton(
                      tooltip: 'Termik alanını daralt',
                      onPressed:
                          _radius <= 100
                              ? null
                              : () => setState(
                                () => _radius = (_radius / 2).clamp(100, 1000),
                              ),
                      icon: const Icon(Icons.add),
                    ),
                    IconButton(
                      tooltip: 'Termik alanını genişlet',
                      onPressed:
                          _radius >= 1000
                              ? null
                              : () => setState(
                                () => _radius = (_radius * 2).clamp(100, 1000),
                              ),
                      icon: const Icon(Icons.remove),
                    ),
                  ],
                ),
              ),
            ),
        ],
      ),
    );
    final info = _instruments(flight, estimate, live, guidance);
    return LayoutBuilder(
      builder: (context, box) {
        final wide = box.maxWidth > box.maxHeight && box.maxWidth >= 460;
        return Padding(
          padding: const EdgeInsets.all(8),
          child: Column(
            children: [
              SizedBox(
                height: 48,
                child: Row(
                  children: [
                    Expanded(
                      child: _tab(
                        'Harita',
                        Icons.map_outlined,
                        !_thermal,
                        () => setState(() => _thermal = false),
                      ),
                    ),
                    Expanded(
                      child: _tab(
                        'Termik',
                        Icons.radar,
                        _thermal,
                        () => setState(() => _thermal = true),
                      ),
                    ),
                    const SizedBox(width: 8),
                    IconButton(
                      key: const ValueKey('flight-areas'),
                      tooltip: 'Kalkış ve iniş alanları',
                      visualDensity: VisualDensity.compact,
                      onPressed: () => _showFlightAreas(flight),
                      icon: const Icon(Icons.layers_outlined, size: 20),
                    ),
                    Tooltip(
                      message:
                          'Yeşil: yükseliş · Kırmızı: çöküş · Gri: vario verisi yok',
                      child: Row(
                        children: [
                          Icon(
                            Icons.arrow_upward,
                            size: 17,
                            color: liftColor(1),
                          ),
                          Icon(
                            Icons.arrow_downward,
                            size: 17,
                            color: liftColor(-1),
                          ),
                        ],
                      ),
                    ),
                  ],
                ),
              ),
              Padding(
                padding: const EdgeInsets.symmetric(vertical: 6, horizontal: 4),
                child: Row(
                  children: [
                    Icon(
                      live ? Icons.gps_fixed : Icons.gps_off,
                      size: 15,
                      color: live ? scheme.primary : scheme.error,
                    ),
                    const SizedBox(width: 5),
                    Expanded(
                      child: Text(
                        live && !flight.active && devicePreview != null
                            ? 'Cihaz GPS · alan seçimine hazır'
                            : live
                            ? flight.gpsStatus
                            : flight.active
                            ? 'GPS bekleniyor · son konum canlı değil'
                            : current != null
                            ? 'Uçuş tamamlandı · son uçuş izi'
                            : 'Uçuş kaydı kapalı',
                        maxLines: 1,
                        overflow: TextOverflow.ellipsis,
                        style: const TextStyle(fontSize: 11),
                      ),
                    ),
                    Text(
                      _thermal ? 'İnternetsiz' : 'Çevrimiçi',
                      style: TextStyle(
                        color: scheme.onSurfaceVariant,
                        fontSize: 9,
                        fontWeight: FontWeight.w600,
                      ),
                    ),
                  ],
                ),
              ),
              Expanded(
                child:
                    wide
                        ? Row(
                          key: const ValueKey('navigation-landscape'),
                          children: [
                            SizedBox(
                              width: 156,
                              child: Align(
                                alignment: Alignment.topCenter,
                                child: FittedBox(
                                  fit: BoxFit.scaleDown,
                                  alignment: Alignment.topCenter,
                                  child: SizedBox(width: 156, child: info),
                                ),
                              ),
                            ),
                            const SizedBox(width: 8),
                            Expanded(child: scene),
                          ],
                        )
                        : Column(
                          key: const ValueKey('navigation-portrait'),
                          children: [
                            info,
                            const SizedBox(height: 6),
                            Expanded(child: scene),
                          ],
                        ),
              ),
              if (!wide)
                SizedBox(
                  height: 26,
                  child: Align(
                    alignment: Alignment.centerLeft,
                    child: Text(
                      _thermal
                          ? estimate == null
                              ? 'Merkez için düzenli dönüş ve yükseliş bekleniyor'
                              : 'Artı işareti: tahmini merkez · rüzgâr düzeltmesi yok'
                          : flight.landingTarget == null
                          ? 'Cihaz alandayken “İniş alanı seç”e dokun'
                          : 'Renkli daire: iniş alanı · çizgi: hedef yönü',
                      maxLines: 1,
                      overflow: TextOverflow.ellipsis,
                      style: TextStyle(
                        fontSize: 10,
                        color: scheme.onSurfaceVariant,
                      ),
                    ),
                  ),
                ),
            ],
          ),
        );
      },
    );
  }

  Widget _tab(
    String text,
    IconData icon,
    bool selected,
    VoidCallback onTap,
  ) => Semantics(
    selected: selected,
    child: TextButton.icon(
      style: TextButton.styleFrom(
        backgroundColor:
            selected ? Theme.of(context).colorScheme.primaryContainer : null,
        shape: RoundedRectangleBorder(borderRadius: BorderRadius.circular(10)),
      ),
      onPressed: onTap,
      icon: Icon(icon, size: 20),
      label: Text(
        text,
        style: TextStyle(
          fontWeight: selected ? FontWeight.w800 : FontWeight.w500,
        ),
      ),
    ),
  );

  Widget _instruments(
    FlightController flight,
    ThermalEstimate? estimate,
    bool live,
    LandingGuidance? guidance,
  ) {
    final ble = flight.ble;
    return LayoutBuilder(
      builder: (context, box) {
        final narrow = box.maxWidth < 220;
        final cells = [
          _value(
            'DİKEY HIZ',
            '${signed(ble.telemetryUsable ? ble.telemetry?.vario : null)} m/s',
            color:
                !ble.telemetryUsable
                    ? null
                    : Theme.of(context).brightness == Brightness.dark
                    ? (ble.telemetry!.vario >= 0
                        ? Colors.greenAccent.shade100
                        : Colors.orange.shade200)
                    : (ble.telemetry!.vario >= 0
                        ? Colors.green.shade800
                        : Colors.deepOrange.shade800),
          ),
          _value(
            'İRTİFA',
            ble.telemetryUsable ? '${ble.telemetry!.altitude.round()} m' : '—',
          ),
          _value(
            'YER HIZI',
            flight.groundSpeed == null
                ? '—'
                : '${flight.groundSpeed!.round()} km/sa',
          ),
        ];
        return Column(
          mainAxisSize: MainAxisSize.min,
          children: [
            Container(
              key: const ValueKey('map-flight-instruments'),
              padding: const EdgeInsets.all(4),
              decoration: BoxDecoration(
                color: Theme.of(context).colorScheme.surfaceContainer,
                borderRadius: BorderRadius.circular(10),
              ),
              child:
                  narrow
                      ? Column(children: cells)
                      : Row(
                        children: [
                          for (final cell in cells) Expanded(child: cell),
                        ],
                      ),
            ),
            _directionPanel(flight, live, vertical: narrow),
            _landingAssistant(flight, guidance, vertical: narrow),
            if (narrow)
              _value(
                _thermal ? 'TERMİK ORT.' : 'UÇULAN YOL',
                _thermal
                    ? '${signed(estimate?.strength)} m/s'
                    : flightDistance(flight.navigation.distance),
              ),
            if (narrow && _glide != null)
              _value(
                'YER SÜZÜLÜŞÜ · 20 SN',
                live && ble.telemetryUsable
                    ? '${_glide!.toStringAsFixed(1)} : 1'
                    : '—',
              ),
          ],
        );
      },
    );
  }

  Widget _landingAssistant(
    FlightController flight,
    LandingGuidance? guidance, {
    required bool vertical,
  }) {
    final scheme = Theme.of(context).colorScheme;
    final target = flight.landingTarget;
    final status = guidance?.reachability ?? LandingReachability.waiting;
    final color = switch (status) {
      LandingReachability.reachable => const Color(0xFF19A66A),
      LandingReachability.marginal => const Color(0xFFE58A00),
      LandingReachability.unreachable => scheme.error,
      LandingReachability.waiting => scheme.primary,
    };
    final statusText = switch (status) {
      LandingReachability.reachable => 'ULAŞILABİLİR',
      LandingReachability.marginal => 'SINIRDA',
      LandingReachability.unreachable => 'ULAŞILAMAZ',
      LandingReachability.waiting => 'HESAP BEKLENİYOR',
    };

    if (target == null) {
      return Padding(
        key: const ValueKey('landing-assistant'),
        padding: const EdgeInsets.only(top: 4),
        child: Material(
          color: scheme.surfaceContainerLow,
          borderRadius: BorderRadius.circular(10),
          clipBehavior: Clip.antiAlias,
          child: InkWell(
            key: const ValueKey('capture-landing-target'),
            onTap: () => _captureArea(flight, takeoff: false),
            child: Padding(
              padding: const EdgeInsets.symmetric(horizontal: 9, vertical: 6),
              child: Row(
                children: [
                  Icon(Icons.flag_outlined, size: 18, color: scheme.primary),
                  const SizedBox(width: 7),
                  const Expanded(
                    child: Column(
                      mainAxisSize: MainAxisSize.min,
                      crossAxisAlignment: CrossAxisAlignment.start,
                      children: [
                        Text(
                          'İniş alanı seç',
                          maxLines: 1,
                          overflow: TextOverflow.ellipsis,
                          style: TextStyle(
                            fontSize: 11,
                            fontWeight: FontWeight.w700,
                          ),
                        ),
                        Text(
                          'Bulunduğun konumu kaydet',
                          maxLines: 1,
                          overflow: TextOverflow.ellipsis,
                          style: TextStyle(fontSize: 8.5),
                        ),
                      ],
                    ),
                  ),
                  Icon(
                    Icons.chevron_right_rounded,
                    size: 17,
                    color: scheme.onSurfaceVariant,
                  ),
                ],
              ),
            ),
          ),
        ),
      );
    }

    Widget metric(String label, String value) => Expanded(
      child: Column(
        mainAxisSize: MainAxisSize.min,
        children: [
          Text(
            label,
            maxLines: 1,
            style: TextStyle(fontSize: 7, color: scheme.onSurfaceVariant),
          ),
          Text(
            value,
            maxLines: 1,
            overflow: TextOverflow.ellipsis,
            style: const TextStyle(fontSize: 10, fontWeight: FontWeight.w800),
          ),
        ],
      ),
    );

    final metrics = [
      metric('MESAFE', flightDistance(guidance?.distanceM)),
      metric(
        'HEDEF',
        guidance == null
            ? '—'
            : '${windDirection(guidance.bearingDeg)} ${guidance.bearingDeg.round()}°',
      ),
      metric(
        'GEREKLİ',
        guidance?.requiredGlideRatio == null
            ? '—'
            : '${guidance!.requiredGlideRatio!.toStringAsFixed(1)}:1',
      ),
      metric(
        'MEVCUT',
        guidance?.observedGlideRatio == null
            ? '—'
            : '${guidance!.observedGlideRatio!.toStringAsFixed(1)}:1',
      ),
      metric(
        'İRTİFA PAYI',
        guidance?.altitudeMarginM == null
            ? '—'
            : '${guidance!.altitudeMarginM!.round()} m',
      ),
    ];

    return Container(
      key: const ValueKey('landing-assistant'),
      margin: const EdgeInsets.only(top: 4),
      padding: const EdgeInsets.fromLTRB(7, 5, 4, 6),
      decoration: BoxDecoration(
        color: color.withValues(alpha: .12),
        borderRadius: BorderRadius.circular(10),
        border: Border.all(color: color.withValues(alpha: .45)),
      ),
      child: Column(
        mainAxisSize: MainAxisSize.min,
        children: [
          Row(
            children: [
              Icon(Icons.flag_rounded, size: 16, color: color),
              const SizedBox(width: 5),
              Expanded(
                child: Text(
                  '$statusText · ${target.radiusM.round()} m alan · ${target.altitudeM.round()} m',
                  key: const ValueKey('landing-reachability'),
                  maxLines: 1,
                  overflow: TextOverflow.ellipsis,
                  style: TextStyle(
                    color: color,
                    fontSize: 9,
                    fontWeight: FontWeight.w900,
                  ),
                ),
              ),
              IconButton(
                key: const ValueKey('clear-landing-target'),
                tooltip: 'İniş noktasını kaldır',
                visualDensity: VisualDensity.compact,
                constraints: const BoxConstraints(minWidth: 30, minHeight: 28),
                padding: EdgeInsets.zero,
                onPressed: flight.clearLandingTarget,
                icon: const Icon(Icons.close, size: 17),
              ),
            ],
          ),
          if (vertical)
            Column(
              children: [
                Row(children: metrics.take(3).toList()),
                const SizedBox(height: 3),
                Row(children: metrics.skip(3).toList()),
              ],
            )
          else
            Row(children: metrics),
        ],
      ),
    );
  }

  Future<void> _captureArea(
    FlightController flight, {
    required bool takeoff,
  }) async {
    final previous = takeoff ? flight.takeoffArea : flight.landingTarget;
    final radius = await _chooseAreaRadius(
      takeoff ? 'Kalkış alanı' : 'İniş alanı',
      previous?.radiusM ?? 50,
    );
    if (radius == null || !mounted) return;
    try {
      final target =
          takeoff
              ? await flight.captureDevicePositionAsTakeoffArea(radius)
              : await flight.captureDevicePositionAsLandingTarget(radius);
      if (!mounted) return;
      ScaffoldMessenger.of(context).showSnackBar(
        SnackBar(
          content: Text(
            '${takeoff ? 'Kalkış' : 'İniş'} alanı kaydedildi · ${target.radiusM.round()} m yarıçap · ${target.altitudeM.round()} m',
          ),
        ),
      );
    } on StateError catch (error) {
      if (!mounted) return;
      ScaffoldMessenger.of(
        context,
      ).showSnackBar(SnackBar(content: Text(error.message.toString())));
    }
  }

  Future<double?> _chooseAreaRadius(String title, double initial) async {
    var radius = initial.clamp(20, 200).roundToDouble();
    return showDialog<double>(
      context: context,
      builder:
          (dialogContext) => StatefulBuilder(
            builder:
                (context, setDialogState) => AlertDialog(
                  title: Text(title),
                  content: Column(
                    mainAxisSize: MainAxisSize.min,
                    children: [
                      const Text(
                        'Cihaz alanın merkezindeyken yaklaşık alan yarıçapını seçin.',
                      ),
                      const SizedBox(height: 12),
                      Text(
                        '${radius.round()} m',
                        style: const TextStyle(
                          fontSize: 22,
                          fontWeight: FontWeight.w800,
                        ),
                      ),
                      Slider(
                        key: const ValueKey('flight-area-radius'),
                        value: radius,
                        min: 20,
                        max: 200,
                        divisions: 18,
                        label: '${radius.round()} m',
                        onChanged:
                            (value) => setDialogState(() => radius = value),
                      ),
                    ],
                  ),
                  actions: [
                    TextButton(
                      onPressed: () => Navigator.pop(dialogContext),
                      child: const Text('İptal'),
                    ),
                    FilledButton(
                      onPressed: () => Navigator.pop(dialogContext, radius),
                      child: const Text('Bulunduğum yeri kaydet'),
                    ),
                  ],
                ),
          ),
    );
  }

  Future<void> _showFlightAreas(FlightController flight) async {
    final action = await showDialog<String>(
      context: context,
      builder:
          (dialogContext) => AlertDialog(
            title: const Text('Uçuş alanları'),
            content: SingleChildScrollView(
              child: Column(
                mainAxisSize: MainAxisSize.min,
                crossAxisAlignment: CrossAxisAlignment.stretch,
                children: [
                  Text(
                    flight.takeoffArea == null
                        ? 'Kalkış alanı kaydedilmedi'
                        : 'Kalkış: ${flight.takeoffArea!.radiusM.round()} m yarıçap · ${flight.takeoffArea!.altitudeM.round()} m',
                  ),
                  const SizedBox(height: 6),
                  FilledButton.tonalIcon(
                    onPressed: () => Navigator.pop(dialogContext, 'takeoff'),
                    icon: const Icon(Icons.flight_takeoff),
                    label: const Text('Burayı kalkış alanı yap'),
                  ),
                  if (flight.takeoffArea != null) ...[
                    TextButton(
                      onPressed:
                          () => Navigator.pop(dialogContext, 'topLanding'),
                      child: const Text('Kalkış alanını iniş hedefi yap'),
                    ),
                    TextButton(
                      onPressed:
                          () => Navigator.pop(dialogContext, 'clearTakeoff'),
                      child: const Text('Kalkış alanını kaldır'),
                    ),
                  ],
                  const Divider(height: 24),
                  Text(
                    flight.landingTarget == null
                        ? 'İniş alanı kaydedilmedi'
                        : 'İniş: ${flight.landingTarget!.radiusM.round()} m yarıçap · ${flight.landingTarget!.altitudeM.round()} m',
                  ),
                  const SizedBox(height: 6),
                  FilledButton.tonalIcon(
                    onPressed: () => Navigator.pop(dialogContext, 'landing'),
                    icon: const Icon(Icons.flag_outlined),
                    label: const Text('Burayı iniş alanı yap'),
                  ),
                  if (flight.landingTarget != null)
                    TextButton(
                      onPressed:
                          () => Navigator.pop(dialogContext, 'clearLanding'),
                      child: const Text('İniş alanını kaldır'),
                    ),
                ],
              ),
            ),
            actions: [
              TextButton(
                onPressed: () => Navigator.pop(dialogContext),
                child: const Text('Kapat'),
              ),
            ],
          ),
    );
    if (!mounted || action == null) return;
    switch (action) {
      case 'takeoff':
        await _captureArea(flight, takeoff: true);
        return;
      case 'landing':
        await _captureArea(flight, takeoff: false);
        return;
      case 'topLanding':
        await flight.useTakeoffAreaAsLandingTarget();
        return;
      case 'clearTakeoff':
        await flight.clearTakeoffArea();
        return;
      case 'clearLanding':
        await flight.clearLandingTarget();
        return;
    }
  }

  Widget _directionPanel(
    FlightController flight,
    bool live, {
    required bool vertical,
  }) {
    final scheme = Theme.of(context).colorScheme;
    final course = live ? flight.course : null;
    final wind = _wind;
    final windDirectionCell = _directionCell(
      key: const ValueKey('wind-direction-indicator'),
      label: 'RÜZGÂR',
      angle: wind == null ? null : (wind.fromDegrees + 180) % 360,
      color:
          wind == null || wind.confidence < .55
              ? scheme.error
              : Colors.cyan.shade700,
      value:
          wind == null
              ? 'Yön bekleniyor'
              : '${windDirection(wind.fromDegrees)}\'den',
      detail: wind == null ? '—' : '${wind.fromDegrees.round()}°',
      tooltip:
          wind == null
              ? 'Rüzgâr yönü için düzenli bir tam dönüş yapın.'
              : 'Ok, rüzgârın gittiği yönü gösterir. Rüzgâr ${windDirection(wind.fromDegrees)} yönünden esiyor.',
    );
    final glideDirectionCell = _directionCell(
      key: const ValueKey('glide-direction-indicator'),
      label: 'SÜZÜLÜŞ',
      angle: course,
      color: course == null ? scheme.outline : Colors.orange.shade700,
      value:
          course == null
              ? 'Yön bekleniyor'
              : '${windDirection(course)} · ${course.round()}°',
      detail:
          _glide == null
              ? 'oran bekleniyor'
              : '${_glide!.toStringAsFixed(1)} : 1',
      tooltip: 'Ok, GPS yer izine göre süzülüş yönünü gösterir.',
    );
    final windReliable = wind != null && wind.confidence >= .55;
    final windStatus = 'Rüzgâr hesabı · ${windConfidenceText(wind)}';
    final windSpeedCell = Tooltip(
      message:
          wind == null
              ? 'Rüzgâr hızı için düzenli bir tam dönüş yapın.'
              : '${(wind.speedMps * 3.6).round()} km/sa · ${windConfidenceText(wind)}',
      child: Container(
        key: const ValueKey('wind-estimate'),
        padding: const EdgeInsets.symmetric(horizontal: 6, vertical: 4),
        child: Column(
          mainAxisSize: MainAxisSize.min,
          children: [
            Icon(
              Icons.air_rounded,
              size: 18,
              color: windReliable ? Colors.cyan.shade700 : scheme.error,
            ),
            const SizedBox(height: 2),
            Text(
              'RÜZGÂR HIZI',
              maxLines: 1,
              style: TextStyle(
                color: windReliable ? Colors.cyan.shade700 : scheme.error,
                fontSize: 8,
                fontWeight: FontWeight.w800,
              ),
            ),
            Text(
              wind == null
                  ? '-- km/sa'
                  : '${(wind.speedMps * 3.6).round()} km/sa',
              maxLines: 1,
              style: const TextStyle(fontSize: 11, fontWeight: FontWeight.w800),
            ),
          ],
        ),
      ),
    );
    final directionCells =
        vertical
            ? Column(
              children: [
                windDirectionCell,
                Divider(height: 8, color: scheme.outlineVariant),
                windSpeedCell,
                Divider(height: 8, color: scheme.outlineVariant),
                glideDirectionCell,
              ],
            )
            : Row(
              children: [
                Expanded(child: windDirectionCell),
                SizedBox(
                  height: 42,
                  child: VerticalDivider(color: scheme.outlineVariant),
                ),
                Expanded(child: windSpeedCell),
                SizedBox(
                  height: 42,
                  child: VerticalDivider(color: scheme.outlineVariant),
                ),
                Expanded(child: glideDirectionCell),
              ],
            );
    return Container(
      key: const ValueKey('direction-indicators'),
      margin: const EdgeInsets.only(top: 4),
      padding: const EdgeInsets.symmetric(horizontal: 6, vertical: 5),
      decoration: BoxDecoration(
        color: scheme.surfaceContainerLow,
        borderRadius: BorderRadius.circular(10),
      ),
      child: Column(
        mainAxisSize: MainAxisSize.min,
        children: [
          directionCells,
          Divider(height: 9, color: scheme.outlineVariant),
          Tooltip(
            message:
                windReliable
                    ? 'Rüzgâr yönü ve hızı kullanılabilir.'
                    : 'Rüzgâr yönü ve hızı için düzenli bir tam dönüş yapın.',
            child: Row(
              mainAxisAlignment: MainAxisAlignment.center,
              children: [
                Icon(
                  windReliable
                      ? Icons.verified_outlined
                      : Icons.info_outline_rounded,
                  size: 12,
                  color: windReliable ? scheme.tertiary : scheme.error,
                ),
                const SizedBox(width: 4),
                Flexible(
                  child: Text(
                    windStatus,
                    key: const ValueKey('wind-confidence'),
                    maxLines: 1,
                    overflow: TextOverflow.ellipsis,
                    textAlign: TextAlign.center,
                    style: TextStyle(
                      color:
                          windReliable ? scheme.onSurfaceVariant : scheme.error,
                      fontSize: 8,
                      fontWeight: FontWeight.w700,
                    ),
                  ),
                ),
              ],
            ),
          ),
        ],
      ),
    );
  }

  Widget _directionCell({
    required Key key,
    required String label,
    required double? angle,
    required Color color,
    required String value,
    required String detail,
    required String tooltip,
  }) => Tooltip(
    message: tooltip,
    child: Row(
      key: key,
      mainAxisSize: MainAxisSize.min,
      children: [
        SizedBox(
          width: 36,
          height: 36,
          child: DecoratedBox(
            decoration: BoxDecoration(
              shape: BoxShape.circle,
              border: Border.all(color: color.withValues(alpha: .55)),
            ),
            child: Stack(
              alignment: Alignment.center,
              children: [
                const Align(
                  alignment: Alignment.topCenter,
                  child: Text('K', style: TextStyle(fontSize: 7)),
                ),
                angle == null
                    ? Icon(Icons.more_horiz, size: 20, color: color)
                    : Transform.rotate(
                      key: ValueKey('${key.toString()}-arrow'),
                      angle: angle * math.pi / 180,
                      child: Icon(
                        Icons.navigation_rounded,
                        size: 22,
                        color: color,
                      ),
                    ),
              ],
            ),
          ),
        ),
        const SizedBox(width: 6),
        Flexible(
          child: Column(
            crossAxisAlignment: CrossAxisAlignment.start,
            mainAxisSize: MainAxisSize.min,
            children: [
              Text(
                label,
                maxLines: 1,
                style: TextStyle(
                  color: color,
                  fontSize: 9,
                  fontWeight: FontWeight.w800,
                ),
              ),
              Text(
                value,
                maxLines: 1,
                overflow: TextOverflow.ellipsis,
                style: const TextStyle(
                  fontSize: 10,
                  fontWeight: FontWeight.w700,
                ),
              ),
              Text(
                detail,
                maxLines: 1,
                overflow: TextOverflow.ellipsis,
                style: const TextStyle(fontSize: 8),
              ),
            ],
          ),
        ),
      ],
    ),
  );

  Widget _value(String label, String value, {Color? color}) => Padding(
    padding: const EdgeInsets.symmetric(horizontal: 4, vertical: 3),
    child: Column(
      crossAxisAlignment: CrossAxisAlignment.start,
      children: [
        Text(
          label,
          maxLines: 1,
          overflow: TextOverflow.ellipsis,
          style: TextStyle(
            fontSize: 9,
            letterSpacing: 0.4,
            color: Theme.of(context).colorScheme.onSurfaceVariant,
          ),
        ),
        SizedBox(
          height: 24,
          child: FittedBox(
            fit: BoxFit.scaleDown,
            alignment: Alignment.centerLeft,
            child: Text(
              value,
              style: TextStyle(
                fontSize: 21,
                fontWeight: FontWeight.w800,
                color: color,
                fontFeatures: const [FontFeature.tabularFigures()],
              ),
            ),
          ),
        ),
      ],
    ),
  );
}
