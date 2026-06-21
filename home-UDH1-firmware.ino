// =====================================================================
//  UDH1 - Firmware base (teleop + ROS 2)
//  Baseado no firmware original que fez o robô andar reto.
//  Agora aceita comando ASSINADO por roda (frente, ré, giro, curva).
//
//  Protocolo (115200 baud):
//    Recebe:  CMD:cmdEsq;cmdDir\n   -> floats em [-1.0, 1.0]
//                                      sinal = sentido, módulo = quanto do range
//    Envia:   ODO:pulsosEsq;pulsosDir;dt_ms\n
//
//  ORDEM: ESQUERDA primeiro, DIREITA depois (igual ao base_driver).
// =====================================================================

#include <PinChangeInterrupt.h>

#define PIN_L_DIR   4
#define PIN_L_PWM   5
#define PIN_L_BREAK 11
#define PIN_R_DIR   7
#define PIN_R_PWM   9
#define PIN_R_BREAK 13

#define ODO_L    10
#define ODO_A_L  2
#define ODO_R    6
#define ODO_A_R  3

// =====================================================================
//  CALIBRAÇÃO DE PWM POR LADO
//  MAX = cap de segurança (vem do teu código que andava reto).
//  MIN = PWM mínimo pra a roda vencer o atrito e começar a girar.
//        >>> ESTES MIN SÃO CHUTE INICIAL: AJUSTE NO ROBÔ <<<
//        Suba devagar até a roda começar a girar sozinha sem travar.
// =====================================================================
const int ESQ_MIN_PWM = 8;
const int ESQ_MAX_PWM = 13;   // cap original (lado esquerdo)
const int DIR_MIN_PWM = 12;
const int DIR_MAX_PWM = 20;   // cap original (lado direito)

const float DEADBAND = 0.05;  // abaixo disso, a roda para (zona morta)

// --- correção de rumo (só no "andar reto") ---
const float KP_RETO    = 0.5;   // ganho: começa baixo e vai subindo
const int   MAX_CORRECAO = 4;    // limite de ajuste no PWM (range é pequeno)
const float TOL_RETO   = 0.10;  // |cmdEsq - cmdDir| < isso => considera "reto"

const unsigned long INTERVAL_MS = 20;
const unsigned long TIMEOUT_MS  = 500;

unsigned long tempoAnterior = 0;
unsigned long tempoCmd      = 0;

volatile long pulsosEsq = 0;
volatile long pulsosDir = 0;

float cmdEsq = 0.0;   // [-1, 1]
float cmdDir = 0.0;   // [-1, 1]

// estado do controlador de rumo
long offsetEsq = 0;
long offsetDir = 0;
bool retoAtivo = false;

// ---------------------------------------------------------------------
void setup() {
  Serial.begin(115200);

  pinMode(PIN_L_DIR, OUTPUT);
  pinMode(PIN_L_PWM, OUTPUT);
  pinMode(PIN_L_BREAK, OUTPUT);
  pinMode(PIN_R_DIR, OUTPUT);
  pinMode(PIN_R_PWM, OUTPUT);
  pinMode(PIN_R_BREAK, OUTPUT);

  pinMode(ODO_L, INPUT_PULLUP);
  pinMode(ODO_A_L, INPUT_PULLUP);
  pinMode(ODO_R, INPUT_PULLUP);
  pinMode(ODO_A_R, INPUT_PULLUP);

  attachPinChangeInterrupt(digitalPinToPCINT(ODO_A_L), countEsqA, CHANGE);
  attachPinChangeInterrupt(digitalPinToPCINT(ODO_L),   countEsqB, CHANGE);
  attachPinChangeInterrupt(digitalPinToPCINT(ODO_A_R), countDirA, CHANGE);
  attachPinChangeInterrupt(digitalPinToPCINT(ODO_R),   countDirB, CHANGE);

  moverMotor(0, 0);
}

// ---------------------------------------------------------------------
void loop() {
  // ----- recebe comando -----
  while (Serial.available() > 0) {
    String input = Serial.readStringUntil('\n');
    if (input.startsWith("CMD:")) {
      int sep = input.indexOf(';', 4);
      if (sep != -1) {
        // ESQUERDA primeiro, DIREITA depois
        cmdEsq = input.substring(4, sep).toFloat();
        cmdDir = input.substring(sep + 1).toFloat();
        tempoCmd = millis();
      }
    }
  }

  // ----- malha de controle a cada INTERVAL_MS -----
  unsigned long tempoAgora = millis();
  unsigned long dt_ms = tempoAgora - tempoAnterior;

  if (dt_ms >= INTERVAL_MS) {
    noInterrupts();
    long pEsq = pulsosEsq;
    long pDir = pulsosDir;
    interrupts();

    // envia odometria
    Serial.print("ODO:");
    Serial.print(pEsq); Serial.print(";");
    Serial.print(pDir); Serial.print(";");
    Serial.println(dt_ms);

    bool comandoValido = (tempoAgora - tempoCmd < TIMEOUT_MS);
    bool querMover = comandoValido &&
                     (fabs(cmdEsq) > DEADBAND || fabs(cmdDir) > DEADBAND);

    if (querMover) {
      controlar(pEsq, pDir);
    } else {
      retoAtivo = false;
      moverMotor(0, 0);
    }

    tempoAnterior = tempoAgora;
  }
}

// ---------------------------------------------------------------------
//  Mapeia comando [-1,1] -> PWM do lado, respeitando MIN/MAX e deadband.
//  Retorna só o MÓDULO do PWM (o sinal é tratado no controlar()).
// ---------------------------------------------------------------------
int mapearPwm(float cmd, int minPwm, int maxPwm) {
  float a = fabs(cmd);
  if (a < DEADBAND) return 0;
  if (a > 1.0) a = 1.0;
  return (int)(minPwm + (maxPwm - minPwm) * a + 0.5);
}

// ---------------------------------------------------------------------
void controlar(long pEsq, long pDir) {
  int magEsq = mapearPwm(cmdEsq, ESQ_MIN_PWM, ESQ_MAX_PWM);
  int magDir = mapearPwm(cmdDir, DIR_MIN_PWM, DIR_MAX_PWM);

  // "andar reto" = frente, os dois lados positivos e parecidos
  bool reto = (cmdEsq > DEADBAND) && (cmdDir > DEADBAND) &&
              (fabs(cmdEsq - cmdDir) < TOL_RETO);

  if (reto) {
    if (!retoAtivo) {           // acabou de entrar em modo reto -> zera referência
      offsetEsq = pEsq;
      offsetDir = pDir;
      retoAtivo = true;
    }
    // distância relativa desde o início do trecho reto
    long relEsq = pEsq - offsetEsq;
    long relDir = pDir - offsetDir;

    // erro > 0 -> esquerda adiantada -> robô puxou pra direita
    long erro = relEsq - relDir;
    int correcao = (int)(KP_RETO * erro);
    correcao = constrain(correcao, -MAX_CORRECAO, MAX_CORRECAO);

    // freia o lado adiantado e acelera o atrasado
    magEsq = constrain(magEsq - correcao, 0, ESQ_MAX_PWM);
    magDir = constrain(magDir + correcao, 0, DIR_MAX_PWM);
  } else {
    retoAtivo = false;
  }

  int sgnEsq = (cmdEsq >= 0) ? 1 : -1;
  int sgnDir = (cmdDir >= 0) ? 1 : -1;

  moverMotor(sgnEsq * magEsq, sgnDir * magDir);
}

// ---------------------------------------------------------------------
//  esq, dir ASSINADOS: sinal = sentido, módulo = PWM.
//  Forward original: L_DIR=1 (HIGH), R_DIR=0 (LOW).
// ---------------------------------------------------------------------
void moverMotor(int esq, int dir) {
  // ---- LADO ESQUERDO ----
  if (esq == 0) {
    digitalWrite(PIN_L_BREAK, LOW);
    analogWrite(PIN_L_PWM, 0);
  } else {
    digitalWrite(PIN_L_DIR, esq > 0 ? HIGH : LOW);
    digitalWrite(PIN_L_BREAK, LOW);
    analogWrite(PIN_L_PWM, abs(esq));
  }

  // ---- LADO DIREITO ----
  if (dir == 0) {
    digitalWrite(PIN_R_BREAK, LOW);
    analogWrite(PIN_R_PWM, 0);
  } else {
    digitalWrite(PIN_R_DIR, dir > 0 ? LOW : HIGH);
    digitalWrite(PIN_R_BREAK, LOW);
    analogWrite(PIN_R_PWM, abs(dir));
  }
}

// =====================================================================
//  ENCODERS (idênticos ao original)
// =====================================================================
void countEsqA() {
  bool a = digitalRead(ODO_A_L);
  bool b = digitalRead(ODO_L);
  if (a ^ b) pulsosEsq++; else pulsosEsq--;
}
void countEsqB() {
  bool a = digitalRead(ODO_A_L);
  bool b = digitalRead(ODO_L);
  if (a == b) pulsosEsq++; else pulsosEsq--;
}
void countDirA() {
  bool a = digitalRead(ODO_A_R);
  bool b = digitalRead(ODO_R);
  if (a ^ b) pulsosDir--; else pulsosDir++;
}
void countDirB() {
  bool a = digitalRead(ODO_A_R);
  bool b = digitalRead(ODO_R);
  if (a == b) pulsosDir--; else pulsosDir++;
}
