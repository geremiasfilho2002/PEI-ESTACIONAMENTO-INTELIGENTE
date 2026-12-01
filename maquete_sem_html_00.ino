#include <Wire.h>
#include <LiquidCrystal_I2C.h>
#include <ESP32Servo.h>

// ==================================================
// PINOS DOS SENSORES
// ==================================================

const int SENSOR_ENTRADA = 27;
const int SENSOR_SAIDA = 32;

const int SENSOR_VAGA_1 = 14;
const int SENSOR_VAGA_2 = 26;
const int SENSOR_VAGA_3 = 25;
const int SENSOR_VAGA_4 = 33;

// ==================================================
// PINO E ÂNGULOS DO SERVO
// ==================================================

const int PINO_SERVO = 13;

const int ANGULO_FECHADA = 20;
const int ANGULO_ABERTA = 80;

// ==================================================
// LCD I2C
// ==================================================

const int SDA_LCD = 21;
const int SCL_LCD = 22;

LiquidCrystal_I2C lcd(0x27, 16, 2);
Servo cancela;

// ==================================================
// CONFIGURAÇÕES DE TEMPO
// ==================================================

const unsigned long TEMPO_MINIMO_ABERTA = 3000;
const unsigned long INTERVALO_LEITURA = 100;
const unsigned long INTERVALO_LCD = 500;
const unsigned long INTERVALO_SERIAL = 2000;

// ==================================================
// CONTROLE DA CANCELA
// ==================================================

enum MotivoAbertura {
  NENHUM,
  ABERTURA_ENTRADA,
  ABERTURA_SAIDA
};

bool cancelaAberta = false;
MotivoAbertura motivoAtual = NENHUM;

unsigned long momentoAbertura = 0;
unsigned long ultimaLeitura = 0;
unsigned long ultimaAtualizacaoLCD = 0;
unsigned long ultimaMensagemSerial = 0;

// ==================================================
// FUNÇÕES DOS SENSORES
// ==================================================

bool sensorDetectou(int pino) {
  // Os sensores usados no projeto detectam com LOW.
  return digitalRead(pino) == LOW;
}

bool vagaOcupada(int pino) {
  return sensorDetectou(pino);
}

int contarVagasOcupadas() {
  int ocupadas = 0;

  if (vagaOcupada(SENSOR_VAGA_1)) {
    ocupadas++;
  }

  if (vagaOcupada(SENSOR_VAGA_2)) {
    ocupadas++;
  }

  if (vagaOcupada(SENSOR_VAGA_3)) {
    ocupadas++;
  }

  if (vagaOcupada(SENSOR_VAGA_4)) {
    ocupadas++;
  }

  return ocupadas;
}

int contarVagasLivres() {
  return 4 - contarVagasOcupadas();
}

// ==================================================
// CONTROLE DO LCD
// ==================================================

void limparLinhaLCD(int linha) {
  lcd.setCursor(0, linha);
  lcd.print("                ");
}

void atualizarLCD() {
  int vagasOcupadas = contarVagasOcupadas();
  int vagasLivres = 4 - vagasOcupadas;

  limparLinhaLCD(0);
  lcd.setCursor(0, 0);
  lcd.print("Livres: ");
  lcd.print(vagasLivres);
  lcd.print(" Ocup:");
  lcd.print(vagasOcupadas);

  limparLinhaLCD(1);
  lcd.setCursor(0, 1);

  if (cancelaAberta) {
    if (motivoAtual == ABERTURA_ENTRADA) {
      lcd.print("Entrada liberada");
    } else if (motivoAtual == ABERTURA_SAIDA) {
      lcd.print("Saida liberada");
    } else {
      lcd.print("Cancela aberta");
    }
  } else if (sensorDetectou(SENSOR_ENTRADA) && vagasLivres == 0) {
    lcd.print("Estacionamento");
    // A linha será reduzida porque o LCD possui 16 colunas.
    limparLinhaLCD(1);
    lcd.setCursor(0, 1);
    lcd.print("Estacionamento");
  } else {
    lcd.print("Cancela fechada");
  }
}

// ==================================================
// CONTROLE DO SERVO
// ==================================================

void abrirCancela(MotivoAbertura motivo) {
  if (cancelaAberta) {
    return;
  }

  cancela.write(ANGULO_ABERTA);
  cancelaAberta = true;
  motivoAtual = motivo;
  momentoAbertura = millis();

  if (motivo == ABERTURA_ENTRADA) {
    Serial.println("Cancela aberta pela entrada.");
  } else if (motivo == ABERTURA_SAIDA) {
    Serial.println("Cancela aberta pela saida.");
  }
}

void fecharCancela() {
  if (!cancelaAberta) {
    return;
  }

  cancela.write(ANGULO_FECHADA);
  cancelaAberta = false;
  motivoAtual = NENHUM;

  Serial.println("Cancela fechada.");
}

// ==================================================
// MONITOR SERIAL
// ==================================================

void mostrarStatusSerial() {
  int ocupadas = contarVagasOcupadas();
  int livres = 4 - ocupadas;

  Serial.println();
  Serial.println("----------------------------");

  Serial.print("Entrada GPIO 27: ");
  Serial.println(
    sensorDetectou(SENSOR_ENTRADA)
      ? "VEICULO DETECTADO"
      : "LIVRE"
  );

  Serial.print("Vaga 1 GPIO 14: ");
  Serial.println(
    vagaOcupada(SENSOR_VAGA_1)
      ? "OCUPADA"
      : "LIVRE"
  );

  Serial.print("Vaga 2 GPIO 26: ");
  Serial.println(
    vagaOcupada(SENSOR_VAGA_2)
      ? "OCUPADA"
      : "LIVRE"
  );

  Serial.print("Vaga 3 GPIO 25: ");
  Serial.println(
    vagaOcupada(SENSOR_VAGA_3)
      ? "OCUPADA"
      : "LIVRE"
  );

  Serial.print("Vaga 4 GPIO 33: ");
  Serial.println(
    vagaOcupada(SENSOR_VAGA_4)
      ? "OCUPADA"
      : "LIVRE"
  );

  Serial.print("Saida GPIO 32: ");
  Serial.println(
    sensorDetectou(SENSOR_SAIDA)
      ? "VEICULO DETECTADO"
      : "LIVRE"
  );

  Serial.print("Vagas livres: ");
  Serial.println(livres);

  Serial.print("Cancela: ");
  Serial.println(cancelaAberta ? "ABERTA" : "FECHADA");

  Serial.println("----------------------------");
}

// ==================================================
// CONFIGURAÇÃO INICIAL
// ==================================================

void setup() {
  Serial.begin(115200);

  pinMode(SENSOR_ENTRADA, INPUT);
  pinMode(SENSOR_SAIDA, INPUT);

  pinMode(SENSOR_VAGA_1, INPUT);
  pinMode(SENSOR_VAGA_2, INPUT);
  pinMode(SENSOR_VAGA_3, INPUT);
  pinMode(SENSOR_VAGA_4, INPUT);

  // Inicializa o I2C nos pinos definidos
  Wire.begin(SDA_LCD, SCL_LCD);

  // Inicializa o LCD
  lcd.init();
  lcd.backlight();
  lcd.clear();

  lcd.setCursor(0, 0);
  lcd.print("Estacionamento");

  lcd.setCursor(0, 1);
  lcd.print("Iniciando...");
  delay(1500);

  // Inicializa o servo
  cancela.setPeriodHertz(50);
  cancela.attach(PINO_SERVO, 500, 2400);

  cancela.write(ANGULO_FECHADA);
  cancelaAberta = false;
  motivoAtual = NENHUM;

  Serial.println("Sistema iniciado.");
  Serial.println("Entrada abre somente com vaga livre.");
  Serial.println("Saida abre quando detectar veiculo.");

  atualizarLCD();
}

// ==================================================
// LOOP PRINCIPAL
// ==================================================

void loop() {
  if (millis() - ultimaLeitura < INTERVALO_LEITURA) {
    return;
  }

  ultimaLeitura = millis();

  bool entradaDetectada = sensorDetectou(SENSOR_ENTRADA);
  bool saidaDetectada = sensorDetectou(SENSOR_SAIDA);

  int vagasLivres = contarVagasLivres();

  // ----------------------------------------------
  // Entrada:
  // só abre se houver vaga livre
  // ----------------------------------------------

  if (!cancelaAberta && entradaDetectada) {
    if (vagasLivres > 0) {
      abrirCancela(ABERTURA_ENTRADA);
    } else {
      if (millis() - ultimaMensagemSerial >= 2000) {
        Serial.println("Estacionamento lotado.");
        Serial.println("Cancela permanece fechada.");
        ultimaMensagemSerial = millis();
      }
    }
  }

  // ----------------------------------------------
  // Saída:
  // abre independentemente das vagas
  // ----------------------------------------------

  if (!cancelaAberta && saidaDetectada) {
    abrirCancela(ABERTURA_SAIDA);
  }

  // ----------------------------------------------
  // Fechamento da cancela
  // ----------------------------------------------

  if (cancelaAberta) {
    bool sensorLiberado = false;

    if (motivoAtual == ABERTURA_ENTRADA) {
      sensorLiberado = !entradaDetectada;
    } else if (motivoAtual == ABERTURA_SAIDA) {
      sensorLiberado = !saidaDetectada;
    }

    bool tempoCumprido =
      millis() - momentoAbertura >= TEMPO_MINIMO_ABERTA;

    if (sensorLiberado && tempoCumprido) {
      fecharCancela();
    }
  }

  // ----------------------------------------------
  // Atualização do LCD
  // ----------------------------------------------

  if (millis() - ultimaAtualizacaoLCD >= INTERVALO_LCD) {
    ultimaAtualizacaoLCD = millis();
    atualizarLCD();
  }

  // ----------------------------------------------
  // Atualização do Monitor Serial
  // ----------------------------------------------

  if (millis() - ultimaMensagemSerial >= INTERVALO_SERIAL) {
    ultimaMensagemSerial = millis();
    mostrarStatusSerial();
  }
}
