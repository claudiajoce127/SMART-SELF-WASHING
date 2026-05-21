#include <Wire.h>
#include <LiquidCrystal_I2C.h>
#include <Servo.h>

// Dirección del LCD (0x27 o 0x3F)
LiquidCrystal_I2C lcd(0x27, 16, 2);

// Pines del sensor HC-SR04
const int trigPin1 = 7;//pluma 
const int echoPin1 = 6;

const int trigPin2 = 5;  // Segundo sensor 
const int echoPin2 = 4;

// Pines de LEDs
const int ledDistancia = 8;   //rojo LED que indica presencia en sensor1
const int ledFueraRango = 9;  //  verde LED que indica pres
//encia en sensor2

// Variables
long duration1, duration2;
int distance1 = 0, distance2 = 0;
int lastDistance1 = -1; // Para evitar parpadeo LCD

// Servo Pluma de entrada 
Servo myServo1; 
int servoPin = 10; 

// Area de cepillado 
Servo myServo2;
int servoPin2 = 11;

// Area de cepillado2
Servo myServo3;
int servoPin3 = 12;

// Motor / Ventilador (PWM)
int motorPin = 3;

//----------------------------------------------------------

// Variables de estado
bool plumaActivada = false;
bool cepilloActivo = false; // indica que el cepillado automático está en curso
bool abanico = false;
bool cepilladoManual = false; 
bool cepilladoRealizado = false;
bool objetoDetectado = false;
bool estadoAnterior2 = false;


// Lógica para C#
int tiempoCepillado = 0;   // Tiempo que enviará C# (3, 5 o 10 segundos)
bool paqueteSeleccionado = false;
int tiempoVentilador = 0;    
bool ventiladorAuto = false; // Para evitar que se active dos veces
bool sensor1Libre = (distance1 > 10) || (distance1 <= 0) || (distance1 > 400);

// Condiciones del sensor 2 (disponibilidad)
bool sensor2Libre = (distance2 > 40) || (distance2 > 0 && distance2 < 4);

// Si ambos sensores indican que la máquina está libre
bool disponible = sensor1Libre && sensor2Libre;

void setup() {
  Serial.begin(9600);

  // Iniciar LCD
  lcd.init();
  lcd.backlight();
  lcd.setCursor(0,0);
  lcd.print("Sensor Distancia");
  lcd.setCursor(0,1);
  lcd.print("Iniciando...");
  delay(1200);
  lcd.clear();

  // Configurar pines primer sensor
  pinMode(trigPin1, OUTPUT);
  pinMode(echoPin1, INPUT);

  // Configurar pines segundo sensor
  pinMode(trigPin2, OUTPUT);
  pinMode(echoPin2, INPUT);

  pinMode(ledDistancia, OUTPUT);
  pinMode(ledFueraRango, OUTPUT);

  // Configurar salida del motor
  pinMode(motorPin, OUTPUT);

  // Configurar servos
  myServo1.attach(servoPin);
  myServo2.attach(servoPin2);
  myServo3.attach(servoPin3);

  // Posiciones neutras
  myServo1.write(0);
  myServo2.write(90);
  myServo3.write(90);

  Serial.println("Sistema iniciado");
}

int medirDistancia(int trigPin, int echoPin, unsigned long timeout = 30000UL) {
  digitalWrite(trigPin, LOW);
  delayMicroseconds(2);
  digitalWrite(trigPin, HIGH);
  delayMicroseconds(10);
  digitalWrite(trigPin, LOW);

  unsigned long dur = pulseIn(echoPin, HIGH, timeout);
  if (dur == 0) return 0; // sin lectura
  int dist = dur * 0.034 / 2;
  return dist;
}

void ejecutarVentiladorAutomatico() {
    if (tiempoVentilador <= 0 || ventiladorAuto) return;

    ventiladorAuto = true;
    Serial.println("VENTILADOR AUTOMATICO INICIADO");

    analogWrite(motorPin, 255);  // Velocidad fuerte de arranque
    unsigned long inicio = millis();
    unsigned long total = (unsigned long)tiempoVentilador * 1000UL;

    while (millis() - inicio < total) {
        analogWrite(motorPin, 200);  // Velocidad estable
        delay(30);

        // Si llega un comando manual de apagado
        if (Serial.available()) {
            String cmd = Serial.readStringUntil('\n');
            cmd.trim();
            if (cmd == "VENT_OFF") {
                analogWrite(motorPin, 0);
                Serial.println("VENTILADOR AUTOMATICO CANCELADO");
                return;
            }
        }
        paqueteSeleccionado = false;   // ahora sí se consume correctamente
        ventiladorAuto = false;        // importantísimo para que puedas usarlo otra vez
        cepilladoRealizado = false;
    }

    analogWrite(motorPin, 0);
    Serial.println("VENTILADOR AUTOMATICO FINALIZADO");
    analogWrite(motorPin, 0);
    Serial.println("VENTILADOR AUTOMATICO FINALIZADO");

    // REINICIO DE ESTADOS
    paqueteSeleccionado = false;
    ventiladorAuto = false;
    cepilloActivo = false;

    Serial.println("PROCESO:FINAL_LAVADO");
}

void loop() {
  // ====== MEDICIÓN SENSORES ======
  distance1 = medirDistancia(trigPin1, echoPin1);
  distance2 = medirDistancia(trigPin2, echoPin2);

  // ====== RECEPCIÓN DE COMANDOS DESDE C# / PC (ÚNICO BLOQUE) ======
  if (Serial.available()) {
    String comando = Serial.readStringUntil('\n');
    comando.trim();

    // ----------------- PAQUETES C# -------------------
   if (comando == "PAQUETE_BASICO") {
    tiempoCepillado = 3;
    tiempoVentilador = 3;   
    paqueteSeleccionado = true;
    ventiladorAuto = false; 
    Serial.println("PAQUETE: BASICO (3s)");
}
else if (comando == "PAQUETE_ESTANDAR") {
    tiempoCepillado = 5;
    tiempoVentilador = 5;  
    paqueteSeleccionado = true;
    ventiladorAuto = false;
    Serial.println("PAQUETE: ESTANDAR (5s)");
}
else if (comando == "PAQUETE_PREMIUM") {
    tiempoCepillado = 10;
    tiempoVentilador = 8;    //(premium ventilador = 8s)
    paqueteSeleccionado = true;
    ventiladorAuto = false; 
    Serial.println("PAQUETE: PREMIUM (10s/8s)");
}

    // ----------------- BOMBA MANUAL (opcional) -------------------
    else if (comando == "BOMBA_ON") {
        // Aquí conecta tu relé de bomba si tienes uno
        digitalWrite(ledDistancia, HIGH);
        Serial.println("Bomba encendida (simulada con LED)");
    } else if (comando == "BOMBA_OFF") {
        digitalWrite(ledDistancia, LOW);
        Serial.println("Bomba apagada (simulada con LED)");
    }
    // ----------------- CEPILLADO MANUAL -------------------
    else if (comando == "CEPILLAR_ON") {
        cepilladoManual = true;
        Serial.println("Cepillado manual ON");
    } else if (comando == "CEPILLAR_OFF") {
        cepilladoManual = false;
        myServo2.write(90);
        myServo3.write(90);
        Serial.println("Cepillado manual OFF");
    }
    // ----------------- VENTILADOR -------------------
    else if (comando == "VENT_ON") {
        analogWrite(motorPin, 200); // valor válido 0-255
        Serial.println("Ventilador ON");
    } else if (comando == "VENT_OFF") {
        analogWrite(motorPin, 0);
        Serial.println("Ventilador OFF");
    }
  }

  // ====== ACTUALIZACIÓN LCD (solo si cambia) ======
  if (distance1 != lastDistance1) {
    lastDistance1 = distance1;
    lcd.clear();
    lcd.setCursor(0,0);
    lcd.print("Distancia:");
    lcd.setCursor(0,1);
    if (distance1 > 0 && distance1 < 400) {
      lcd.print(distance1);
      lcd.print(" cm   ");
    } else {
      lcd.print("Fuera rango  ");
    }
  }

  // Pequeña espera para evitar interferencias entre lecturas
  delay(50);

  // ====== ENVIO SERIALES UTILES ======
  Serial.print("Sensor 2: ");
  Serial.print(distance2);
  Serial.println(" cm");

  // ====== LÓGICA DE DETECCIÓN DEL OBJETO (distance2) 
  // Usamos rangos (histeresis ligera) en lugar de igualdades exactas
  if (distance2 > 3 && distance2 < 40) {
    objetoDetectado = true;
  } else {
    objetoDetectado = false;
  }

  // CONTROL DE LEDS SEGÚN DISTANCIA SENSOR 
  if (disponible) {
      // Máquina disponible
      digitalWrite(ledDistancia, HIGH);    // LED DISPONIBLE
      digitalWrite(ledFueraRango, LOW);    // LED OCUPADO apagado
  } else {
      // Máquina ocupada
      digitalWrite(ledDistancia, LOW);     // LED DISPONIBLE apagado
      digitalWrite(ledFueraRango, HIGH);   // LED OCUPADO encendido
  }

  // CONTROL DE LA PLUMA DE ACCESO (sensor 1) 
  if (distance1 > 0 && distance1 <= 10 && !plumaActivada) {
    plumaActivada = true;
    Serial.println("Pluma: Objeto detectado. Abriendo...");
    delay(800);
    myServo1.write(90);
    delay(1200);
    myServo1.write(0);
    delay(300);
    Serial.println("Pluma: ciclo completado");
  }
  if (distance1 > 15) {
    plumaActivada = false;
  }

  // ====== CEPILLADO MANUAL (si fue activado por PC) ======
  if (cepilladoManual) {
    // Movimiento continuo mientras el modo esté activo
    myServo2.write(0);
    myServo3.write(0);
    delay(400);
    myServo2.write(180);
    myServo3.write(180);
    delay(400);
  }

  // ====== CEPILLADO AUTOMÁTICO SEGÚN PAQUETE SELECCIONADO ======
  // Solo si: objeto dentro de la zona 20-25 cm, hay paquete, y no está ya en proceso
  if(distance2 > 20 && distance2 <= 25 && paqueteSeleccionado && !cepilloActivo && !cepilladoRealizado)
 {
    cepilloActivo = true;
    Serial.println("Iniciando CEPILLADO AUTOMATICO según paquete...");
    delay(800); // espera breve de seguridad

    unsigned long tiempoInicio = millis();
    unsigned long tiempoTotal = (unsigned long)tiempoCepillado * 1000UL;

    while (millis() - tiempoInicio < tiempoTotal) {
        // Mover ambos servos sincronizados
        myServo2.write(0);
        myServo3.write(0);
        delay(400);
        myServo2.write(180);
        myServo3.write(180);
        delay(400);

        // Allow serial handling during long loops (procesa comandos entrantes)
        if (Serial.available()) {
          // lee pero no sobreescribe paquetes en medio de un cepillado
          String tmp = Serial.readStringUntil('\n');
          tmp.trim();
          // si llega un comando de paro manual, respetarlo
          if (tmp == "CEPILLAR_OFF") {
            cepilladoManual = false;
            myServo2.write(90);
            myServo3.write(90);
            Serial.println("Cepillado manual OFF recibido durante automático");
            break;
          }
        }
    }

    // Regresar servos a posicion neutra
    myServo2.write(90);
    myServo3.write(90);
    delay(200);

    Serial.println("CEPILLADO COMPLETADO");
    cepilloActivo = false;
    cepilladoRealizado = true;

  }

  // ====== VENTILADOR AUTOMÁTICO SEGÚN PAQUETE ======
if (distance2 > 5 && distance2 <= 10 && paqueteSeleccionado && !ventiladorAuto) {
    Serial.println("Ventilador AUTO detectó objeto. Iniciando...");
    ejecutarVentiladorAutomatico();
}

}
