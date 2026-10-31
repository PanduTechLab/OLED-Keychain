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
    final keychain = context.watch<KeychainService>();

    return MaterialApp(
      title: 'Robo Keychain Studio',
      debugShowCheckedModeBanner: false,
      themeMode: keychain.themeMode,
      theme: ThemeData(
        brightness: Brightness.light,
        scaffoldBackgroundColor: const Color(0xFFF6F8FA),
        primaryColor: const Color(0xFF0969DA),
        colorScheme: const ColorScheme.light(
          primary: Color(0xFF0969DA),
          secondary: Color(0xFF218BFF),
          surface: Color(0xFFFFFFFF),
        ),
        appBarTheme: const AppBarTheme(
          backgroundColor: Color(0xFFFFFFFF),
          foregroundColor: Color(0xFF1F2328),
          elevation: 0.5,
        ),
        cardColor: const Color(0xFFFFFFFF),
        useMaterial3: true,
      ),
      darkTheme: ThemeData(
        brightness: Brightness.dark,
        scaffoldBackgroundColor: const Color(0xFF0C1017),
        primaryColor: const Color(0xFF00F2FE),
        colorScheme: const ColorScheme.dark(
          primary: Color(0xFF00F2FE),
          secondary: Color(0xFF4FACFE),
          surface: Color(0xFF151B23),
        ),
        appBarTheme: const AppBarTheme(
          backgroundColor: Color(0xFF151B23),
          foregroundColor: Colors.white,
          elevation: 0,
        ),
        cardColor: const Color(0xFF151B23),
        useMaterial3: true,
      ),
      home: const DashboardScreen(),
    );
  }
}
