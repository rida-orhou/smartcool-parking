@echo off
:: Double-cliquer : ouvre le pare-feu (1883, 8883) et redemarre Mosquitto avec mosquitto.conf
net session >nul 2>&1
if errorlevel 1 (
  powershell -Command "Start-Process '%~f0' -Verb RunAs"
  exit /b
)
cd /d "%~dp0"
netsh advfirewall firewall delete rule name="Mosquitto MQTT" >nul 2>&1
netsh advfirewall firewall add rule name="Mosquitto MQTT" dir=in action=allow protocol=TCP localport=1883,8883 >nul
echo [OK] Pare-feu ouvert pour 1883 et 8883
net stop mosquitto >nul 2>&1
taskkill /IM mosquitto.exe /F >nul 2>&1
echo.
echo ===== IP du PC (a mettre dans MQTT_HOST de secrets.h) =====
ipconfig | findstr /C:"IPv4"
echo.
echo ===== Mosquitto demarre (laisser cette fenetre ouverte) =====
"C:\Program Files\mosquitto\mosquitto.exe" -c "%~dp0mosquitto.conf" -v
pause
