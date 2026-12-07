// ===== Sistema de riego automatizado - Arduino Uno =====

// --- Pines ---
const uint8_t PIN_SENSOR = A0;   // sensor de humedad (analogico)
const uint8_t PIN_BOTON  = 2;    // boton de anulacion (INT0)
const uint8_t PIN_LED    = 8;    // LED indicador de riego
const uint8_t PIN_BOMBA  = 9;    // PWM hacia la base del TIP120

// --- Calibracion del sensor (ajustar con el Monitor Serie) ---
const int ADC_SECO   = 0;        // lectura con suelo seco
const int ADC_HUMEDO = 876;      // lectura con suelo muy humedo

// --- Parametros de control ---
const uint8_t UMBRAL_ON  = 30;   // % humedad: inicia el riego
const uint8_t UMBRAL_OFF = 60;   // % humedad: detiene el riego
const uint8_t PWM_MIN    = 100;  // velocidad minima de la bomba
const uint8_t PWM_MAX    = 255;  // velocidad maxima de la bomba

// --- Variables de estado ---
volatile bool anulacion = false;          // cambia dentro de la interrupcion
volatile unsigned long ultimoBoton = 0;   // para antirrebote
bool regando = false;

// --- Interrupcion del boton: activa o desactiva la anulacion ---
void isrBoton() {
  unsigned long ahora = millis();
  if (ahora - ultimoBoton > 200) {
    anulacion = !anulacion;
    ultimoBoton = ahora;
  }
}

// --- Lee el sensor y lo convierte a porcentaje (0-100) ---
int leerHumedad() {
  int crudo = analogRead(PIN_SENSOR);
  int pct = map(crudo, ADC_SECO, ADC_HUMEDO, 0, 100);
  return constrain(pct, 0, 100);
}

// --- Decide el estado de la bomba (histeresis + PWM proporcional) ---
void controlarBomba(int humedad) {
  if (anulacion) {
    regando = false;
  } else if (humedad < UMBRAL_ON) {
    regando = true;
  } else if (humedad >= UMBRAL_OFF) {
    regando = false;
  }

  if (regando) {
    // mas seco = mas potencia
    int pwm = map(humedad, 0, UMBRAL_ON, PWM_MAX, PWM_MIN);
    pwm = constrain(pwm, PWM_MIN, PWM_MAX);
    analogWrite(PIN_BOMBA, pwm);
    digitalWrite(PIN_LED, HIGH);
  } else {
    analogWrite(PIN_BOMBA, 0);
    digitalWrite(PIN_LED, LOW);
  }
}

// --- Envia datos a la PC por comunicacion serie ---
void reportar(int humedad, int crudo) {
  Serial.print("ADC: ");
  Serial.print(crudo);
  Serial.print(" | Humedad: ");
  Serial.print(humedad);
  Serial.print("% | Bomba: ");
  Serial.print(regando ? "ON" : "OFF");
  Serial.print(" | Anulacion: ");
  Serial.println(anulacion ? "SI" : "NO");
}

void setup() {
  pinMode(PIN_BOMBA, OUTPUT);
  pinMode(PIN_LED, OUTPUT);
  pinMode(PIN_BOTON, INPUT_PULLUP);
  attachInterrupt(digitalPinToInterrupt(PIN_BOTON), isrBoton, FALLING);
  Serial.begin(9600);
}

void loop() {
  int crudo = analogRead(PIN_SENSOR);
  int humedad = leerHumedad();
  controlarBomba(humedad);
  reportar(humedad, crudo);
  delay(300);
}
