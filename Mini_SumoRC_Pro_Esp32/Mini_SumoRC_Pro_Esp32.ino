#include <ps5Controller.h>
///////////////////////////////
#define PIN_PWMA 18   // PWM Motor Izquierdo (A)
#define PIN_AIN1 19   // Direccion 1 Motor A
#define PIN_AIN2 21   // Direccion 2 Motor A
////////////////////////////////////
#define PIN_PWMB 23   // PWM Motor Derecho (B)
#define PIN_BIN1 22   // Direccion 1 Motor B
#define PIN_BIN2 17   // Direccion 2 Motor B
////////////////////////////////////////////
#define PIN_STBY 16   // Habilitacion TB6612FNG (con pull-down 10k en PCB)
#define PIN_LED  2    // LED azul integrado en el ESP32 (indicador de enlace)
////////////////////////////////////////////////////
// Resolucion a 8 bits, 0-255
const int PWM_FREQ = 20000;
const int PWM_RES  = 8;
////////////////////////////////////////////////////////////////
// Ajuste de potencia: 0.50 (50%) normal para precision, 1.0 (100%) con boton R1
const float POTENCIA_NORMAL = 0.50f;
const float POTENCIA_TURBO  = 1.00f;
////////////////////////////////////////////////////
//Se deben invertir estos valores (true / false) si es que algun motor gira al reves al probar
const bool INVERTIR_MOTOR_A = false;
const bool INVERTIR_MOTOR_B = false;

unsigned long ultimoParpadeo = 0;
bool estadoLed = false;

void controlarMotor(int pinPwm, int pinIn1, int pinIn2, int velocidad, bool invertir) {
  if (invertir) velocidad = -velocidad;
  velocidad = constrain(velocidad, -255, 255);

  if (velocidad > 0) {
    // Giro hacia adelante
    digitalWrite(pinIn1, HIGH);
    digitalWrite(pinIn2, LOW);
    ledcWrite(pinPwm, velocidad);
  } else if (velocidad < 0) {
    // Giro en reversa
    digitalWrite(pinIn1, LOW);
    digitalWrite(pinIn2, HIGH);
    ledcWrite(pinPwm, -velocidad);
  } else {
    // Short-brake (freno activo del TB6612FNG para no deslizarse en el dohyo)
    digitalWrite(pinIn1, HIGH);
    digitalWrite(pinIn2, HIGH);
    ledcWrite(pinPwm, 0);
  }
}

void detenerTodo() {
  digitalWrite(PIN_STBY, LOW);
  controlarMotor(PIN_PWMA, PIN_AIN1, PIN_AIN2, 0, false);
  controlarMotor(PIN_PWMB, PIN_BIN1, PIN_BIN2, 0, false);
}

void setup() {
  Serial.begin(115200);

  pinMode(PIN_AIN1, OUTPUT);
  pinMode(PIN_AIN2, OUTPUT);
  pinMode(PIN_BIN1, OUTPUT);
  pinMode(PIN_BIN2, OUTPUT);
  pinMode(PIN_STBY, OUTPUT);
  pinMode(PIN_LED, OUTPUT);

  // Configurar canales PWM en ESP32 
  ledcAttach(PIN_PWMA, PWM_FREQ, PWM_RES);
  ledcAttach(PIN_PWMB, PWM_FREQ, PWM_RES);

  // Failsafe inicial: motores bloqueados hasta enlazar el control
  detenerTodo();

  // Inicia Bluetooth PS5 (zona muerta de 12.5% incluida por defecto)
  ps5.begin();
  ps5.deadzone = 12.5;
  Serial.println("Esperando control PS5 (manten PS + Create para vincular)...");
}

void loop() {
  // FAILSAFE: Si el control se apaga o pierde senal, frena de inmediato
  if (!ps5.isConnected()) {
    detenerTodo();

    // Parpadeo rapido del LED azul mientras busca el control
    if (millis() - ultimoParpadeo >= 250) {
      ultimoParpadeo = millis();
      estadoLed = !estadoLed;
      digitalWrite(PIN_LED, estadoLed);
    }
    return;
  }

  // Control conectado: LED fijo y driver habilitado
  digitalWrite(PIN_LED, HIGH);
  digitalWrite(PIN_STBY, HIGH);

  // Boton Cuadrado: freno total de emergencia (bloquea ambos motores)
  if (ps5.square) {
    controlarMotor(PIN_PWMA, PIN_AIN1, PIN_AIN2, 0, false);
    controlarMotor(PIN_PWMB, PIN_BIN1, PIN_BIN2, 0, false);
    return;
  }

  // Lectura de joysticks (-128 a 127). En DualSense, empujar ARRIBA da valor negativo
  int rawAceleracion = -ps5.ly;  // Stick izquierdo Y: Arriba (+) / Abajo (-)
  int rawGiro        =  ps5.rx;  // Stick derecho X: Derecha (+) / Izquierda (-)

  // Escalar a rango PWM (-255 a 255)
  int throttle = constrain(rawAceleracion * 2, -255, 255);
  int steering = constrain(rawGiro * 2, -255, 255);

  // Multiplicador de potencia (mantener R1 para empuje al 100%)
  float escala = ps5.r1 ? POTENCIA_TURBO : POTENCIA_NORMAL;
  throttle = (int)(throttle * escala);
  steering = (int)(steering * escala);

  // Mezcla diferencial tipo arcade (conduccion con dos sticks)
  int velIzquierda = throttle + steering;
  int velDerecha   = throttle - steering;

  controlarMotor(PIN_PWMA, PIN_AIN1, PIN_AIN2, velIzquierda, INVERTIR_MOTOR_A);
  controlarMotor(PIN_PWMB, PIN_BIN1, PIN_BIN2, velDerecha, INVERTIR_MOTOR_B);
}