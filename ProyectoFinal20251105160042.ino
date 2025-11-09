#include <DHT.h>                                // Librería para manejar sensores DHT (DHT11/DHT22)

#define DHTPIN 8                                // Pin digital donde está conectado el DHT11
#define DHTTYPE DHT11                           // Tipo de sensor DHT utilizado
DHT dht(DHTPIN, DHTTYPE);                       // Instancia del sensor DHT con su pin y tipo

//#include <Adafruit_MLX90614.h>                  // Librería para el sensor infrarrojo MLX90614 (temperatura sin contacto)  
//Adafruit_MLX90614 mlx = Adafruit_MLX90614();    // Instancia del sensor MLX90614

#include <LiquidCrystal_I2C.h>                  // Librería para LCD por interfaz I2C
// Sistema original de electronica 
// --- Configuración del LCD ---
LiquidCrystal_I2C lcd(0x27, 16, 2);             // Objeto LCD en dirección I2C 0x27, 16 columnas x 2 filas

// --- Pines del sensor de temperatura ---
const int SENSOR_TEMP_PIN = 8;                   // Constante (no usada directamente) que indica pin del sensor de temperatura

// --- Pines del simulador de pulso cardíaco ---
const int SENSOR_PULSO_PIN = A0;                 // Entrada analógica para leer señal del pulso (potenciómetro/sensor)
const int BOTON_PIN = 2;                         // Pin del botón para cambiar de modo (temperatura ↔ pulso)

const int pulsePin = A0;                         // Pin analógico que entrega la señal del sensor de pulso (mismo que SENSOR_PULSO_PIN)
int threshold = 550;                             // Umbral para detección/escala de latido (punto medio de la señal)
int bpm = 0;                                     // Variable para almacenar latidos por minuto calculados
 // --- Variables de control ---
int opcion = 2;                                  // Modo actual: 1 = temperatura | 2 = ritmo cardíaco
bool botonAnterior = LOW;                        // Estado previo del botón (para antirrebote por software)
unsigned long ultimaLecturaBoton = 0;            // Marca de tiempo de la última lectura válida del botón
const unsigned long DEBOUNCE_DELAY = 200;        // Tiempo mínimo (ms) para considerar una nueva pulsación (antirrebote)

const int LEDROJO_PIN = 10;                      // Pin del LED rojo (alerta)
const int LEDVERDE_PIN = 11;                     // Pin del LED verde (estado OK)

const int BUZZER_PIN = 12;                       // Pin del zumbador (buzzer) para alarmas
// --- Caracter especial para el símbolo de grado ---
byte simboloGrado[8] = {                         // Definición de carácter personalizado (°) para el LCD
  0b11100,
  0b10100,
  0b11100,
  0b00000,
  0b00000,
  0b00000,
  0b00000,
  0b00000
};

//                  SETUP
void setup() {
  Serial.begin(9600);                            // Inicializa la comunicación serial a 9600 baudios

  // LCD
  pinMode(LEDROJO_PIN, OUTPUT);                  // Configura LED rojo como salida
  pinMode(LEDVERDE_PIN, OUTPUT);                 // Configura LED verde como salida
  pinMode(BUZZER_PIN, OUTPUT);                   // Configura buzzer como salida

  lcd.init();                                    // Inicializa el LCD I2C
  lcd.backlight();                               // Enciende la retroiluminación del LCD
  lcd.createChar(1, simboloGrado);               // Crea el carácter especial (°) en la posición 1
  lcd.clear();                                   // Limpia el LCD
  lcd.setCursor(0, 0);                           // Ubica el cursor en columna 0, fila 0
  lcd.print("Iniciando...");                     // Mensaje de inicio en LCD

  
  dht.begin();                                   // Inicializa el sensor DHT11
  mlx.begin();                                   // Inicializa el sensor MLX90614 (IR sin contacto)
  delay(1000);                                   // Pequeña espera para estabilización
  lcd.clear();                                   // Limpia el LCD
  Serial.println("--- Sistema de Monitoreo de Signos Vitales ---"); // Mensaje por Serial
}

//                  LOOP PRINCIPAL
void loop() {
  leerBoton();                                   // Verifica si se presionó el botón y alterna el modo si corresponde
  
  if(opcion==1){                                 // Si el modo activo es 1 (temperatura)
    // Leer y mostrar temperatura
    float temperatura = leerTemperatura();       // Obtiene la temperatura (°C) desde el DHT11
    mostrarTemperatura(temperatura);             // Muestra la temperatura y estado en el LCD y LEDs
  }
  else if(opcion==2){                            // Si el modo activo es 2 (ritmo cardíaco)
    // Simular el pulso cardíaco
    sensorLatidos();                             // Calcula y muestra BPM a partir de la señal analógica
  }
    
  delay(500);                                    // Pequeña pausa general entre ciclos
  limpiarPantalla();                             // Limpia la pantalla para el siguiente refresco
}

void alertasLed(bool op){                        // Control de LEDs y buzzer según estado (true=OK, false=alerta)
  if(op){
    digitalWrite(LEDVERDE_PIN, HIGH);            // Enciende LED verde
    digitalWrite(LEDROJO_PIN, LOW);              // Apaga LED rojo
  }
  else{
    digitalWrite(LEDVERDE_PIN, LOW);             // Apaga LED verde
    digitalWrite(LEDROJO_PIN, HIGH);             // Enciende LED rojo
     tone(BUZZER_PIN, 1000);                     // Activa buzzer a 1000 Hz (alarma sonora)
    delay(200);                                  // Mantiene el tono por 200 ms
    noTone(BUZZER_PIN);                          // Detiene el buzzer
    delay(200);                                  // Pausa breve tras la alarma
  }
  
}
void limpiarPantalla(){                           // Limpia por completo el contenido del LCD
   lcd.clear();                                   // Vacía ambas líneas del LCD
}
//             FUNCIONES AUXILIARES
void leerBoton() {                                // Lee el estado del botón con antirrebote por software
  bool estadoActual = digitalRead(BOTON_PIN);     // Lee el pin del botón (HIGH/LOW)
  unsigned long tiempoActual = millis();          // Toma el tiempo actual en ms

  if (estadoActual == HIGH &&                     // Detecta flanco de subida (LOW -> HIGH)
      botonAnterior == LOW &&                     // Verifica cambio real respecto al estado previo
      (tiempoActual - ultimaLecturaBoton) > DEBOUNCE_DELAY) { // Verifica ventana de antirrebote
    // Cambiar de modo
    opcion++;                                     // Incrementa el modo
    if (opcion > 2) opcion = 1;                   // Alterna entre 1 y 2 (si pasa de 2, vuelve a 1)

    ultimaLecturaBoton = tiempoActual;            // Actualiza el tiempo de la última pulsación válida
  }

  botonAnterior = estadoActual;                   // Guarda el estado actual para la próxima comparación
}
// --- 1. Leer temperatura del sensor TMP36 ---
float leerTemperatura() {                         // Devuelve la temperatura en °C desde el DHT11
   float temperatura = dht.readTemperature();     // Lectura de temperatura (Celsius) del DHT11
  return temperatura;                             // Retorna el valor leído
}

// --- 2. Mostrar temperatura en el LCD ---
void mostrarTemperatura(float temperaturaC) {     // Muestra la temperatura y estado (fiebre/normal/hipotermia)
  
  lcd.setCursor(0, 0);                            // Posiciona el cursor en la primera línea
  lcd.print("Temp: ");                            // Etiqueta de temperatura
  lcd.print(temperaturaC, 1);                     // Imprime la temperatura con 1 decimal
  lcd.write(1);                                   // Escribe el símbolo de grado (carácter personalizado 1)
  lcd.print("C ");                                // Imprime "C " (Celsius)
  lcd.setCursor(0, 1);                            // Posiciona el cursor en la segunda línea
  if (temperaturaC >= 38.0) {                     // Condición: fiebre (≥ 38.0 °C)
    lcd.print("FIEBRE");                          // Mensaje de alerta
    alertasLed(false);                            // Enciende LED rojo y buzzer
  } else if (temperaturaC > 37.5) {               // Condición: subfebril (> 37.5 °C y < 38 °C)
    lcd.print("Subfebril");                       // Mensaje de estado intermedio
  } else if (temperaturaC >= 36.0 && temperaturaC <= 37.5) { // Rango normal (36.0–37.5 °C)
    lcd.print("Normal");                          // Mensaje de normalidad
     alertasLed(true);                            // LED verde, sin buzzer
  } else if (temperaturaC < 36.0) {               // Condición: hipotermia (< 36 °C)
    lcd.print("Hipotermia");                      // Mensaje de alerta por baja temperatura
     alertasLed(false);                           // LED rojo y buzzer
  }
  Serial.print("Temperatura: ");                  // Log por Serial (texto)
  Serial.print(temperaturaC);                     // Log por Serial (valor)
  Serial.println(" °C");                          // Log por Serial (unidad)
}

void sensorLatidos(){                             // Procesa señal analógica de pulso y muestra BPM/estado
    // Leer señal del sensor de pulso
  int signal = analogRead(pulsePin);              // Lee el valor analógico (0–1023) del pin A0
  if (signal < 10) {                              // Si la señal es muy baja, asume sensor desconectado
    lcd.setCursor(0, 1);                          // Coloca el cursor en segunda línea
    lcd.print("Error Pulso");                     // Mensaje de error en LCD
    Serial.println("Sensor de pulso no conectado");// Aviso por Serial
    alertasLed(false);                            // Alerta visual/sonora
  } else {
    // Simulación de BPM simple (no precisa)
    bpm = map(signal, threshold, 1023, 60, 120);  // Mapea señal (desde umbral) a rango de BPM (60–120)
    lcd.setCursor(0, 0);                          // Cursor a primera línea
    lcd.print("BPM:");                            // Etiqueta BPM
    lcd.print(bpm);                               // Muestra valor BPM estimado
    lcd.setCursor(0, 1);                          // Cursor a segunda línea
    if (bpm > 100) {                              // Si BPM > 100 → posible taquicardia
  // Latidos muy rápidos, posible Taquicardia
     lcd.print("Taquicardia");                    // Mensaje de taquicardia
     alertasLed(false);                           // Alarma visual/sonora
  } else if (bpm >= 60 && bpm <= 100) {           // Rango normal en reposo
  // Latidos normales en reposo (normal)
      lcd.print("Normal");                        // Mensaje de normalidad
      alertasLed(true);                           // LED verde
  } else if (bpm < 60) {                          // Si BPM < 60 → posible bradicardia
  // Latidos muy lentos, posible Bradicardia
      lcd.print("Bradicardia");                   // Mensaje de bradicardia
      alertasLed(false);                          // Alarma visual/sonora
  } else {
  // Manejo de valores no válidos o errores de lectura
    lcd.print("BPM Error");                       // Mensaje de error si cae en caso no contemplado
  }
  }
}

