import 'package:flutter/material.dart';
import 'package:provider/provider.dart';
import 'services/keychain_service.dart';
import 'screens/dashboard_screen.dart';

void main() {
  WidgetsFlutterBinding.ensureInitialized();
  runApp(
    MultiProvider(
      providers: [
        ChangeNotifierProvider(create: (_) => KeychainService()),
      ],
      child: const RoboKeychainApp(),
    ),
  );
}

class RoboKeychainApp extends StatelessWidget {
  const RoboKeychainApp({super.key});

  @override
  Widget build(BuildContext context) {
    return MaterialApp(
      title: 'Robo Keychain Studio',
      debugShowCheckedModeBanner: false,
      theme: ThemeData(
        brightness: Brightness.dark,
        scaffoldBackgroundColor: const Color(0xFF0C1017),
        primaryColor: const Color(0xFF00F2FE),
        colorScheme: const ColorScheme.dark(
          primary: Color(0xFF00F2FE),
          secondary: Color(0xFF4FACFE),
          surface: Color(0xFF151B23),
        ),
        useMaterial3: true,
      ),
      home: const DashboardScreen(),
    );
  }
}
