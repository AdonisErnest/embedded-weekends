#include <DHT.h>
#include <math.h>

const uint8_t THERM_PIN = A0;
const uint8_t DHT_PIN   = 2;
const float   R_FIXED   = 10000.0;   // nominal value from the color bands

// Generic 10k NTC coefficients (same as ELEGOO's lesson). Calibrate later.
const float SH_A = 0.001129148;
const float SH_B = 0.000234125;
const float SH_C = 0.0000000876741;

const unsigned long PERIOD_MS = 2000;  // DHT11 needs at least 1 s between reads
DHT dht(DHT_PIN, DHT11);
unsigned long lastSample = 0;

float readThermistorC(float &adcOut, float &rOut) {
  long sum = 0;
  for (int i = 0; i < 16; i++) {       // average 16 samples to cut noise
    sum += analogRead(THERM_PIN);
    delay(2);
  }
  float adc = sum / 16.0;
  float r   = R_FIXED * (1023.0 / adc - 1.0);
  float lnR = log(r);
  float invT = SH_A + SH_B * lnR + SH_C * lnR * lnR * lnR;  // Steinhart-Hart
  adcOut = adc;
  rOut = r;
  return 1.0 / invT - 273.15;
}

void setup() {
  Serial.begin(115200);
  dht.begin();
  Serial.println("ms,adc,r_ohm,t_therm_c,t_dht_c,rh_pct");
}

void loop() {
  unsigned long now = millis();
  if (now - lastSample < PERIOD_MS) return;   // non-blocking timing with millis()
  lastSample = now;

  float adc, r;
  float tTherm = readThermistorC(adc, r);
  float tDht = dht.readTemperature();
  float rh   = dht.readHumidity();

  Serial.print(now);     Serial.print(',');
  Serial.print(adc, 1);  Serial.print(',');
  Serial.print(r, 0);    Serial.print(',');
  Serial.print(tTherm, 2); Serial.print(',');
  Serial.print(tDht, 1); Serial.print(',');
  Serial.println(rh, 0);
}
