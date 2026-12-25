# RV Scooty Control (ESP32 BLE + Android APK)

इलेक्ट्रिक स्कूटी को **ESP32 BLE (`RV-Scooty-BLE`)** से कंट्रोल करने के लिए पूरा ऑफ़लाइन-फ़र्स्ट प्रोजेक्ट।

## प्रोजेक्ट स्ट्रक्चर
- `firmware/scooty_controller.ino` — ESP32 BLE GATT सर्वर फर्मवेयर
- `www/index.html` — OLED Black (`#000000`) + Liquid Glass कंट्रोल ऐप (Demo Mode, Settings, Safety Lock, Auto-Reconnect)
- `package.json` & `capacitor.config.json` — Capacitor Android कॉन्फ़िगरेशन (`@capacitor-community/bluetooth-le`)
- `.github/workflows/build-apk.yml` — GitHub Actions से ऑटोमैटिक APK बिल्ड

## ESP32 पिनआउट
| ESP32 पिन | फ़ंक्शन |
| --- | --- |
| GPIO 25 | Ignition / ON-OFF रिले (Active LOW) |
| GPIO 26 | Motor Lock रिले (डिफ़ॉल्ट LOCKED) |
| GPIO 27 | Headlight रिले |
| GPIO 14 | Horn / Find रिले (250ms पल्स) |
| GPIO 34 | Battery Voltage सेंसर (R1=100kΩ, R2=3.3kΩ) |

## Android APK कैसे बनाएँ
1. इस फोल्डर को GitHub repo में पुश करें।
2. GitHub पर **Actions** टैब खोलें।
3. `Build Android APK` रन पूरा होने पर `rv-scooty-control-apk` डाउनलोड करें।
