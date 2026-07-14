#include <WiFi.h>
#include <Wire.h>
#include <LiquidCrystal_I2C.h>
#include <Adafruit_VEML6075.h>
#include <RTClib.h>

#include <Firebase_ESP_Client.h>
#include "addons/TokenHelper.h"
#include "addons/RTDBHelper.h"

// ======================================================
// FIREBASE
// ======================================================

#define API_KEY "AIzaSyD1FxkR4j4VpvSjSoTBzX8gY8fAMRBjOTc"
#define DATABASE_URL "rekomendasi-sunscreen-default-rtdb.asia-southeast1.firebasedatabase.app"
#define USER_EMAIL "alfasalamr@gmail.com"
#define USER_PASSWORD "rorobi25"

// ======================================================
// WIFI LIST
// ======================================================

const char* ssidList[] = {
  "Kerjain_Tugas",
  "4G-MIFI-0027",
  "WifiKampus"
};

const char* passList[] = {
  "MAUMASUKSURGAibadah",
  "1234567890",
  "password3"
};

const int wifiCount = sizeof(ssidList) / sizeof(ssidList[0]);

// ======================================================
// OBJECT
// ======================================================

LiquidCrystal_I2C lcd(0x27, 20, 4);
Adafruit_VEML6075 uv = Adafruit_VEML6075();
RTC_DS3231 rtc;

FirebaseData fbdo;
FirebaseAuth auth;
FirebaseConfig config;

// ======================================================
// VARIABEL
// ======================================================

float uva = 0;
float uvb = 0;
float uvIndex = 0;

String spf = "";
String pa = "";
String kelas = "";

unsigned long lastSendMillis = 0;

// ======================================================
// KNN DATASET (k=15) — 250 data dari final250data.csv
// Label: 0=Rendah, 1=Sedang, 2=Tinggi, 3=Sangat Tinggi, 4=Ekstrem
// ======================================================

#define DATASET_SIZE 250
#define KNN_K        15

// Nilai maksimum untuk normalisasi min-max (dari final250data.csv)
#define UVA_MAX 8310.03f
#define UVB_MAX 7153.62f
#define UVI_MAX 14.7f

const float knn_uva[DATASET_SIZE] PROGMEM = {111.19, 134.46, 298.44, 353.19, 357.32, 442.97, 448.28, 467.14, 452.43, 596.36, 617.42, 685.44, 704.42, 588.73, 765.6, 707.08, 710.87, 682.82, 758.96, 835.5, 720.32, 846.51, 879.47, 841.66, 885.92, 882.86, 1113.97, 987.56, 1080.19, 1219.66, 1102.35, 1148.48, 1134.65, 1197.07, 1504.14, 1314.24, 1512.36, 1497.24, 1095.27, 1373.07, 1138.71, 1158.06, 1555.31, 1507.96, 1328.16, 1677.54, 1480.4, 1486.13, 1558.25, 1839.71, 1749.15, 1706.18, 1647.08, 1993.39, 1988.55, 2018.68, 2188.56, 2372.65, 2249.11, 2213.31, 2210.64, 2421.57, 2845.21, 3339.33, 2665.45, 2626.67, 2671.86, 2730.26, 2681.92, 3150.68, 3073.46, 2887.58, 3014.19, 2975.59, 3095.7, 2792.42, 3121.55, 3075.25, 2947.42, 3214.41, 3004.39, 3126.02, 3227.35, 3125.67, 3444.73, 3202.79, 3424.34, 3067.18, 3089.05, 3519.7, 3198.95, 3514.83, 3177.11, 2980.64, 3138.31, 3235.14, 3800.12, 3689.94, 3260.89, 4009.76, 4399.87, 4092.15, 4202.73, 4650.61, 3847.18, 3899.39, 4391.03, 4321.9, 4176.36, 3575.38, 4537.45, 3901.07, 3704.88, 4214.47, 4299.19, 3827.39, 4020.2, 4167.93, 4464.83, 3540.72, 3333.69, 3792.57, 3538.66, 4065.05, 4340.85, 4538.17, 4211.87, 5076.14, 4340.27, 4018.93, 4248.61, 4558.94, 4632.81, 5016.67, 5077.01, 4282.58, 4976.09, 4880.2, 4760.57, 4460.05, 4305.9, 4008.17, 4597.56, 4059.08, 4076.62, 4669.84, 4935.14, 4141.93, 4688.34, 5016.72, 4883.06, 5027.08, 4388.64, 4381.09, 4954.84, 4318.37, 4913.18, 5049.89, 4473.5, 4657.87, 4626.58, 5810.08, 5630.69, 5388.49, 5121.87, 5110.42, 6038.98, 5397.89, 5906.28, 5030.99, 5012.95, 5100.96, 5579.9, 5963.55, 5770.79, 5978.37, 5871.67, 6039.33, 5662.33, 6380.14, 5984.14, 6291.71, 5859.02, 6396.11, 6483.0, 6522.19, 5764.49, 6131.65, 5961.7, 6536.27, 6469.39, 5888.31, 6089.76, 6092.3, 6590.33, 6212.02, 5870.52, 6544.93, 5941.74, 6464.32, 6417.82, 7011.59, 6585.64, 7110.37, 6509.18, 6824.65, 6509.91, 6047.53, 6449.88, 6409.92, 6782.21, 7319.35, 6819.95, 7176.58, 6626.82, 5996.21, 6108.04, 6892.85, 6492.72, 7832.08, 6559.55, 6426.29, 7251.74, 6498.55, 6726.02, 6389.22, 6532.55, 7977.21, 6779.54, 6410.94, 6488.85, 6679.77, 7634.71, 7799.8, 8137.11, 8072.46, 7927.42, 7255.35, 7788.87, 7569.31, 7140.95, 7333.46, 7556.79, 7479.91, 8310.03, 8059.1, 8176.57, 7742.47, 8070.63, 8006.98};

const float knn_uvb[DATASET_SIZE] PROGMEM = {97.61, 134.63, 238.82, 296.94, 282.26, 321.87, 346.66, 332.28, 378.59, 487.42, 479.12, 526.13, 506.13, 504.47, 481.72, 581.39, 558.12, 556.31, 526.53, 538.84, 661.9, 594.06, 604.84, 607.09, 679.5, 715.85, 706.34, 791.27, 782.49, 729.14, 818.74, 787.13, 958.83, 1001.93, 945.08, 992.92, 960.53, 995.61, 1115.47, 1167.6, 1270.72, 1296.76, 1140.44, 1164.18, 1282.86, 1136.03, 1203.8, 1301.32, 1193.05, 1330.1, 1449.92, 1192.96, 1326.48, 1344.06, 1540.41, 1394.85, 1566.58, 1605.75, 1682.74, 1613.67, 1698.13, 1844.44, 1831.15, 1863.23, 2124.66, 1986.28, 2195.89, 1920.08, 2188.31, 2081.16, 1847.7, 2132.29, 2170.81, 2168.87, 2089.85, 2192.13, 2139.14, 2118.09, 2272.2, 2123.22, 2097.08, 2159.03, 2453.53, 2114.33, 2230.2, 2180.16, 2507.99, 2351.92, 2456.96, 2714.95, 2693.22, 2505.05, 2487.96, 2627.12, 2474.05, 2627.63, 2273.41, 2462.32, 2738.73, 2147.39, 2530.23, 2565.89, 2226.99, 2478.7, 2800.13, 2835.08, 2463.99, 2507.62, 2708.37, 2591.03, 2296.69, 2608.42, 2659.35, 2730.63, 2750.61, 2956.8, 3483.38, 2749.45, 2695.75, 3210.99, 3280.26, 2885.99, 3363.03, 3352.15, 3411.02, 3076.08, 3250.73, 3051.0, 3386.43, 3639.54, 3200.63, 2993.56, 3176.8, 3148.14, 3236.92, 3287.4, 2962.09, 3126.86, 3158.11, 2914.63, 3357.74, 3233.97, 3284.61, 3452.4, 3684.78, 3040.22, 3303.29, 3502.7, 3244.74, 3608.13, 3592.92, 3453.34, 4005.52, 3657.8, 3516.79, 3851.0, 3764.5, 3769.26, 3543.25, 3221.87, 3709.86, 3694.73, 3872.57, 4195.15, 3652.33, 3927.83, 3727.16, 3779.09, 4175.5, 4139.87, 3940.59, 4219.61, 3999.65, 4101.08, 4468.76, 4133.59, 4477.84, 4598.59, 4346.33, 4140.02, 4799.43, 4247.55, 4924.38, 4675.35, 4307.42, 4228.31, 4526.01, 4789.26, 4363.89, 4794.11, 4582.93, 4741.57, 4577.49, 4885.64, 4851.14, 4859.71, 4471.59, 4738.53, 5380.46, 4682.83, 4863.19, 4775.26, 4952.32, 4391.97, 4916.24, 5016.54, 4973.29, 5001.25, 5230.83, 5218.49, 4809.23, 4926.28, 5324.46, 4582.67, 5476.59, 5572.61, 5762.55, 5390.66, 5282.66, 5232.4, 6092.84, 5693.72, 5343.55, 5559.33, 5831.94, 5604.32, 5993.46, 5457.81, 6768.65, 5744.41, 6021.94, 6285.54, 6020.48, 6209.17, 6266.68, 5857.27, 5993.87, 6049.93, 6377.55, 6007.89, 6639.58, 6643.33, 6870.84, 6024.89, 6345.0, 6442.59, 6396.31, 7153.62, 6463.72, 7003.68};

const float knn_uvi[DATASET_SIZE] PROGMEM = {0.21, 0.29, 0.52, 0.66, 0.66, 0.73, 0.74, 0.79, 0.87, 1.06, 1.11, 1.14, 1.14, 1.16, 1.21, 1.24, 1.26, 1.26, 1.29, 1.3, 1.33, 1.37, 1.38, 1.45, 1.54, 1.62, 1.65, 1.73, 1.82, 1.82, 1.9, 2.0, 2.03, 2.16, 2.18, 2.18, 2.27, 2.28, 2.36, 2.47, 2.53, 2.54, 2.59, 2.59, 2.59, 2.64, 2.7, 2.74, 2.79, 2.87, 3.03, 3.07, 3.08, 3.22, 3.25, 3.3, 3.49, 3.79, 3.84, 3.95, 4.0, 4.08, 4.3, 4.45, 4.54, 4.55, 4.66, 4.78, 4.78, 4.8, 4.83, 4.93, 4.94, 4.97, 4.99, 5.01, 5.03, 5.11, 5.11, 5.12, 5.14, 5.18, 5.19, 5.2, 5.33, 5.43, 5.53, 5.53, 5.55, 5.58, 5.63, 5.64, 5.66, 5.68, 5.75, 5.8, 5.83, 5.85, 5.89, 5.98, 6.05, 6.11, 6.17, 6.17, 6.23, 6.28, 6.31, 6.32, 6.32, 6.35, 6.39, 6.41, 6.45, 6.63, 6.65, 6.73, 6.77, 6.87, 6.87, 6.88, 6.88, 6.93, 7.08, 7.17, 7.19, 7.24, 7.25, 7.26, 7.31, 7.33, 7.34, 7.34, 7.51, 7.54, 7.56, 7.62, 7.63, 7.63, 7.64, 7.65, 7.69, 7.7, 7.71, 7.78, 7.8, 7.85, 7.92, 7.92, 7.95, 7.95, 8.01, 8.01, 8.02, 8.08, 8.18, 8.22, 8.28, 8.31, 8.34, 8.51, 8.57, 8.76, 8.85, 8.87, 8.91, 8.93, 9.04, 9.1, 9.12, 9.15, 9.15, 9.24, 9.31, 9.7, 9.9, 9.95, 9.96, 9.97, 9.98, 10.11, 10.18, 10.27, 10.28, 10.32, 10.4, 10.41, 10.43, 10.44, 10.49, 10.5, 10.51, 10.51, 10.53, 10.56, 10.7, 10.71, 10.81, 10.84, 10.86, 10.86, 11.02, 11.04, 11.06, 11.06, 11.06, 11.12, 11.16, 11.22, 11.27, 11.44, 11.52, 11.54, 11.64, 11.78, 11.84, 11.86, 11.88, 11.97, 12.03, 12.09, 12.13, 12.16, 12.19, 12.2, 12.29, 12.31, 12.33, 12.43, 12.65, 12.7, 12.74, 12.98, 13.04, 13.17, 13.34, 13.36, 13.37, 13.41, 13.41, 13.63, 13.64, 13.65, 13.81, 14.21, 14.24, 14.3, 14.35, 14.38, 14.38, 14.7};

const uint8_t knn_label[DATASET_SIZE] PROGMEM = {0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 3, 3, 3, 3, 3, 3, 3, 3, 3, 3, 3, 3, 3, 3, 3, 3, 3, 3, 3, 3, 3, 3, 3, 3, 3, 3, 3, 3, 3, 3, 3, 3, 3, 3, 3, 3, 3, 3, 3, 3, 3, 3, 3, 3, 3, 3, 3, 3, 3, 3, 4, 4, 4, 4, 4, 4, 4, 4, 4, 4, 4, 4, 4, 4, 4, 4, 4, 4, 4, 4, 4, 4, 4, 4, 4, 4, 4, 4, 4, 4, 4, 4, 4, 4, 4, 4, 4, 4, 4, 4, 4, 4, 4, 4, 4, 4, 4, 4, 4, 4};

// ======================================================
// KNN — Klasifikasi dengan k=15
// Mengembalikan: 0=Rendah, 1=Sedang, 2=Tinggi, 3=Sangat Tinggi, 4=Ekstrem
// ======================================================

uint8_t classifyKNN(float inputUVA, float inputUVB, float inputUVI)
{
  // Normalisasi input (min-max, min=0)
  float normUVA = inputUVA / UVA_MAX;
  float normUVB = inputUVB / UVB_MAX;
  float normUVI = inputUVI / UVI_MAX;

  // Simpan jarak K tetangga terdekat
  float kDist[KNN_K];
  uint8_t kLabel[KNN_K];

  // Inisialisasi dengan nilai besar
  for (int i = 0; i < KNN_K; i++)
  {
    kDist[i]  = 1e9;
    kLabel[i] = 0;
  }

  // Hitung jarak Euclidean ke setiap data training
  for (int i = 0; i < DATASET_SIZE; i++)
  {
    float dUVA = normUVA - (pgm_read_float(&knn_uva[i]) / UVA_MAX);
    float dUVB = normUVB - (pgm_read_float(&knn_uvb[i]) / UVB_MAX);
    float dUVI = normUVI - (pgm_read_float(&knn_uvi[i]) / UVI_MAX);

    float dist = sqrt(dUVA * dUVA + dUVB * dUVB + dUVI * dUVI);

    // Masukkan ke dalam daftar K tetangga jika lebih dekat
    for (int j = 0; j < KNN_K; j++)
    {
      if (dist < kDist[j])
      {
        // Geser yang lama ke kanan
        for (int m = KNN_K - 1; m > j; m--)
        {
          kDist[m]  = kDist[m - 1];
          kLabel[m] = kLabel[m - 1];
        }
        kDist[j]  = dist;
        kLabel[j] = pgm_read_byte(&knn_label[i]);
        break;
      }
    }
  }

  // Voting mayoritas dari K tetangga
  uint8_t votes[5] = {0, 0, 0, 0, 0};
  for (int j = 0; j < KNN_K; j++)
  {
    votes[kLabel[j]]++;
  }

  uint8_t bestClass = 0;
  uint8_t bestVote  = 0;
  for (int c = 0; c < 5; c++)
  {
    if (votes[c] > bestVote)
    {
      bestVote  = votes[c];
      bestClass = c;
    }
  }

  return bestClass;
}

// ======================================================
// SPF & PA dari hasil KNN
// ======================================================

String getSPF(uint8_t kelasKNN)
{
  switch (kelasKNN)
  {
    case 0:  return "SPF 15";
    case 1:  return "SPF 30";
    case 2:  return "SPF 50";
    case 3:  return "SPF 50+";
    default: return "SPF 50+";
  }
}

String getPA(uint8_t kelasKNN)
{
  switch (kelasKNN)
  {
    case 0:  return "PA+";
    case 1:  return "PA++";
    case 2:  return "PA+++";
    case 3:  return "PA++++";
    default: return "PA++++";
  }
}

String getKelas(uint8_t kelasKNN)
{
  switch (kelasKNN)
  {
    case 0:  return "Rendah";
    case 1:  return "Sedang";
    case 2:  return "Tinggi";
    case 3:  return "Sangat Tinggi";
    default: return "Ekstrem";
  }
}

// ======================================================
// WIFI
// ======================================================

bool connectWiFi()
{
    if (WiFi.status() == WL_CONNECTED)
    {
        return true;
    }

    for (int i = 0; i < wifiCount; i++)
    {
        Serial.print("Mencoba WiFi : ");
        Serial.println(ssidList[i]);
        WiFi.disconnect();
        delay(200);
        WiFi.begin(ssidList[i], passList[i]);

        unsigned long startTime = millis();

        while (WiFi.status() != WL_CONNECTED &&
               millis() - startTime < 10000)
        {
            delay(500);
            Serial.print(".");
        }

        if (WiFi.status() == WL_CONNECTED)
        {
            Serial.println();
            Serial.println("WiFi Connected");
            Serial.println(WiFi.localIP());
            return true;
        }
    }

    return false;
}

// ======================================================
// NTP SYNC RTC
// ======================================================

void syncRTC()
{
  configTime(
    7 * 3600,
    0,
    "pool.ntp.org",
    "time.nist.gov"
  );

  struct tm timeinfo;

  if (getLocalTime(&timeinfo))
  {
    rtc.adjust(DateTime(
      timeinfo.tm_year + 1900,
      timeinfo.tm_mon + 1,
      timeinfo.tm_mday,
      timeinfo.tm_hour,
      timeinfo.tm_min,
      timeinfo.tm_sec
    ));

    Serial.println("RTC Sync Success");


  }
}

// ======================================================
// LCD
// ======================================================

void updateLCD()
{
  DateTime now = rtc.now();


  // ===== UVI =====
lcd.setCursor(0,0);
lcd.print("UVI :      ");
lcd.setCursor(6,0);
lcd.print(uvIndex,1);

// ===== SPF =====
lcd.setCursor(0,1);
lcd.print("SPF :      ");
lcd.setCursor(6,1);
lcd.print(spf);

// ===== PA =====
lcd.setCursor(0,2);
lcd.print("PA  :      ");
lcd.setCursor(6,2);
lcd.print(pa);
  lcd.setCursor(0, 3);

  char buf[20];
  sprintf(
    buf,
    "%02d:%02d:%02d",
    now.hour(),
    now.minute(),
    now.second()
  );
  lcd.print(buf);
}

// ======================================================
// FIREBASE
// ======================================================

void sendFirebase()
{
  DateTime now = rtc.now();

  char key[30];
  sprintf(
    key,
    "%04d-%02d-%02d_%02d-%02d-%02d",
    now.year(),
    now.month(),
    now.day(),
    now.hour(),
    now.minute(),
    now.second()
  );

  String path = "/DataUV/" + String(key);

  FirebaseJson json;

  json.set("uva",      uva);
  json.set("uvb",      uvb);
  json.set("uv_index", uvIndex);
  json.set("kelas",    kelas);
  json.set("spf",      spf);
  json.set("pa",       pa);

  char timestamp[25];
  sprintf(
    timestamp,
    "%04d-%02d-%02d %02d:%02d:%02d",
    now.year(),
    now.month(),
    now.day(),
    now.hour(),
    now.minute(),
    now.second()
  );
  json.set("timestamp", timestamp);

  if (Firebase.RTDB.setJSON(&fbdo, path.c_str(), &json))
  {
    Serial.println("Firebase Success");
  }
  else
  {
    Serial.println("Firebase Failed");
    Serial.println(fbdo.errorReason());
  }
}

// ======================================================
// SETUP
// ======================================================

void setup()
{
  Serial.begin(115200);

  Wire.begin(21, 22);

  lcd.init();
  lcd.backlight();

  lcd.clear();
  lcd.setCursor(0, 0);
  lcd.print("Init System...");

  if (!uv.begin())
  {
    lcd.setCursor(0, 1);
    lcd.print("VEML6075 Error");
    while (1);
  }

  if (!rtc.begin())
  {
    lcd.setCursor(0, 1);
    lcd.print("RTC Error");
    while (1);
  }

if (connectWiFi())
{
    syncRTC();

    config.api_key = API_KEY;
    config.database_url = DATABASE_URL;

    auth.user.email = USER_EMAIL;
    auth.user.password = USER_PASSWORD;

    Firebase.begin(&config, &auth);
    Firebase.reconnectWiFi(true);
    unsigned long start = millis();

    while (!Firebase.ready() && millis() - start < 10000)
{
    delay(100);
}

if (Firebase.ready())
{
    Serial.println("Firebase Ready");
}
else
{
    Serial.println("Firebase belum siap.");
}

}

  lastSendMillis = millis();

  lcd.clear();
}

// ======================================================
// LOOP
// ======================================================

void loop()
{
  // ==================================================
  // BACA SENSOR
  // ==================================================

  uva      = uv.readUVA();
  uvb      = uv.readUVB();
  uvIndex  = uv.readUVI();

  // ==================================================
  // KLASIFIKASI KNN (k=15)
  // ==================================================

  uint8_t kelasKNN = classifyKNN(uva, uvb, uvIndex);

  kelas = getKelas(kelasKNN);
  spf   = getSPF(kelasKNN);
  pa    = getPA(kelasKNN);

  // ==================================================
  // LCD
  // ==================================================

  updateLCD();

  unsigned long currentMillis = millis();



// ==================================================
// KIRIM DATA SETIAP 5 MENIT
// ==================================================

if (currentMillis - lastSendMillis >= 300000)
{
    // Cek apakah WiFi masih tersambung
    if (WiFi.status() != WL_CONNECTED)
    {
        Serial.println("WiFi terputus, mencoba reconnect...");

        connectWiFi();
    }

    // Jika sudah tersambung kirim ke Firebase
    if (WiFi.status() == WL_CONNECTED)
    {
       unsigned long start = millis();

      while (!Firebase.ready() && millis() - start < 10000)
      {
          delay(100);
      }

      if (Firebase.ready())
      {
          sendFirebase();
      }
      else
      {
          Serial.println("Firebase belum siap.");
      }
    }
    else
    {
        Serial.println("WiFi tidak tersedia, data tidak dikirim.");
    }

    lastSendMillis = currentMillis;
}

  delay(1000);
}
