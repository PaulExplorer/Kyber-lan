import 'dart:async';
import 'dart:io';

import 'package:fluent_ui/fluent_ui.dart';
import 'package:kyber/kyber.dart';
import 'package:kyber_launcher/core/config/colors.dart';
import 'package:kyber_launcher/core/routing/app_router.dart';
import 'package:kyber_launcher/features/maxima/helper/maxima_helper.dart';
import 'package:kyber_launcher/gen/fonts.gen.dart';
import 'package:kyber_launcher/shared/ui/buttons/button.dart';
import 'package:kyber_launcher/shared/ui/dialog/kyber_dialog.dart';
import 'package:kyber_launcher/shared/ui/elements/kyber_input.dart';
import 'package:kyber_launcher/shared/ui/elements/kyber_tab_bar.dart';

const _defaultLanPort = 25200;

class LanPlayDialog extends StatefulWidget {
  const LanPlayDialog({super.key});

  @override
  State<LanPlayDialog> createState() => _LanPlayDialogState();
}

class _LanPlayDialogState extends State<LanPlayDialog> {
  int _selectedTab = 0;

  // Join fields
  String _hostIp = '';
  String _port = '$_defaultLanPort';
  String _password = '';

  String? _error;
  List<String> _localIps = const [];

  @override
  void initState() {
    super.initState();
    _loadLocalIps();
  }

  Future<void> _loadLocalIps() async {
    try {
      final interfaces = await NetworkInterface.list(
        type: InternetAddressType.IPv4,
        includeLoopback: false,
      );
      final ips = interfaces
          .expand((interface) => interface.addresses)
          .map((address) => address.address)
          .toList();
      if (mounted) {
        setState(() => _localIps = ips);
      }
    } catch (_) {
      // Ignore: the user can still host without knowing their address.
    }
  }

  void _launch(InitializeRequest request) {
    final rootContext = navigatorKey.currentContext;
    if (rootContext == null) {
      return;
    }

    Navigator.of(context).pop();
    unawaited(
      MaximaHelper.requestGameLaunch(
        rootContext,
        initializeRequest: request,
        lanMode: true,
      ),
    );
  }

  void _hostGame() {
    Navigator.of(context).pop();
    router.go('/server_host?lan=1');
  }

  void _joinGame() {
    final ip = _hostIp.trim();
    if (ip.isEmpty) {
      setState(() => _error = 'Please enter the host IP address.');
      return;
    }

    final port = int.tryParse(_port.trim());
    if (port == null || port < 1 || port > 65535) {
      setState(() => _error = 'Please enter a valid port (1-65535).');
      return;
    }

    setState(() => _error = null);
    _launch(
      InitializeRequest(
        joinServer: JoinServerRequest(
          type: JoinServerType.DIRECT,
          ip: ip,
          port: port,
          spectate: false,
          // The LAN server password (if any) is presented through the join
          // token; the module checks it against the hosting password.
          joinToken: _password.trim(),
        ),
      ),
    );
  }

  Widget _buildHostTab() {
    return Column(
      crossAxisAlignment: CrossAxisAlignment.stretch,
      mainAxisSize: MainAxisSize.min,
      children: [
        const Text('HOST A LAN GAME'),
        const SizedBox(height: 6),
        const Text(
          'Open the Host page to configure your map rotation, mods, server '
          'settings and in-game controls, then launch your LAN server.\n\n'
          'Other players on your local network can connect to your IP on '
          'port $_defaultLanPort. Mods are supported but must match on every '
          'client.',
          style: TextStyle(color: kWhiteColor, fontSize: 12),
        ),
        const SizedBox(height: 16),
        Row(
          children: [
            const Text('YOUR LAN IP: '),
            Expanded(
              child: Text(
                _localIps.isEmpty ? 'UNKNOWN' : _localIps.join(', '),
                style: TextStyle(color: kActiveColor),
                overflow: TextOverflow.ellipsis,
              ),
            ),
          ],
        ),
        const SizedBox(height: 12),
      ],
    );
  }

  Widget _buildJoinTab() {
    return Column(
      crossAxisAlignment: CrossAxisAlignment.stretch,
      mainAxisSize: MainAxisSize.min,
      children: [
        const Text('JOIN A LAN GAME'),
        const SizedBox(height: 6),
        const Text(
          'Ask the host for their local IP address. The default port is '
          '$_defaultLanPort.',
          style: TextStyle(color: kWhiteColor, fontSize: 12),
        ),
        const SizedBox(height: 16),
        const Text('HOST IP ADDRESS'),
        const SizedBox(height: 4),
        KyberInput(
          initialValue: _hostIp,
          placeholder: '192.168.1.10',
          onChanged: (value) => _hostIp = value,
        ),
        const SizedBox(height: 10),
        const Text('PORT'),
        const SizedBox(height: 4),
        KyberInput(
          initialValue: _port,
          placeholder: '$_defaultLanPort',
          onChanged: (value) => _port = value,
        ),
        const SizedBox(height: 10),
        const Text('SERVER PASSWORD'),
        const SizedBox(height: 4),
        KyberInput(
          initialValue: _password,
          placeholder: 'Leave empty if the server has no password',
          isSensitive: true,
          onChanged: (value) => _password = value,
        ),
      ],
    );
  }

  @override
  Widget build(BuildContext context) {
    return KyberContentDialog(
      title: Text('LAN PLAY'.toUpperCase()),
      constraints: const BoxConstraints(maxWidth: 650, maxHeight: 620),
      content: SizedBox(
        width: 550,
        child: SingleChildScrollView(
          child: Column(
            mainAxisSize: MainAxisSize.min,
            children: [
              SizedBox(
                height: 35,
                child: KyberTabBar(
                  selectedIndex: _selectedTab,
                  onChanged: (index) => setState(() {
                    _selectedTab = index;
                    _error = null;
                  }),
                  tabs: const [
                    Text(
                      'HOST',
                      style: TextStyle(
                        fontFamily: FontFamily.battlefrontUI,
                        fontWeight: FontWeight.bold,
                        fontSize: 15,
                      ),
                    ),
                    Text(
                      'JOIN',
                      style: TextStyle(
                        fontFamily: FontFamily.battlefrontUI,
                        fontWeight: FontWeight.bold,
                        fontSize: 15,
                      ),
                    ),
                  ],
                ),
              ),
              const SizedBox(height: 16),
              if (_selectedTab == 0) _buildHostTab() else _buildJoinTab(),
              if (_error != null) ...[
                const SizedBox(height: 10),
                Text(
                  _error!,
                  style: TextStyle(color: Colors.red),
                ),
              ],
            ],
          ),
        ),
      ),
      actions: [
        KyberButton(
          text: 'CANCEL',
          onPressed: () => Navigator.of(context).pop(),
        ),
        KyberButton(
          text: _selectedTab == 0 ? 'HOST GAME' : 'JOIN GAME',
          onPressed: _selectedTab == 0 ? _hostGame : _joinGame,
        ),
      ],
    );
  }
}
