#include <Wire.h>
#include <WiFi.h>
#include <WebServer.h>
#include <LiquidCrystal_I2C.h>
#include <ESP32Servo.h>


// WI-FI
const char* NOME_WIFI = "VICTOR";
const char* SENHA_WIFI = "victor3547t";

WebServer servidor(80);

// PINOS DOS SENSORES

const int SENSOR_ENTRADA = 27;
const int SENSOR_SAIDA = 32;

const int SENSOR_VAGA_1 = 14;
const int SENSOR_VAGA_2 = 26;
const int SENSOR_VAGA_3 = 25;
const int SENSOR_VAGA_4 = 33;

// PINO E ÂNGULOS DO SERVO

const int PINO_SERVO = 13;

const int ANGULO_FECHADA = 20;
const int ANGULO_ABERTA = 80;


// LCD I2C

const int SDA_LCD = 21;
const int SCL_LCD = 22;

LiquidCrystal_I2C lcd(0x27, 16, 2);
Servo cancela;

// INTERVALOS

const unsigned long TEMPO_MINIMO_ABERTA = 3000;
const unsigned long INTERVALO_LEITURA = 100;
const unsigned long INTERVALO_LCD = 500;
const unsigned long INTERVALO_SERIAL = 2000;


// Estado da alavanca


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


// Estado dos sensores

bool entradaDetectada = false;
bool saidaDetectada = false;

bool vaga1Ocupada = false;
bool vaga2Ocupada = false;
bool vaga3Ocupada = false;
bool vaga4Ocupada = false;

// html

const char paginaHTML[] PROGMEM = R"rawliteral(
<!DOCTYPE html>
<html lang="pt-BR">
<head>
  <meta charset="UTF-8">
  <meta name="viewport" content="width=device-width, initial-scale=1">
  <meta name="theme-color" content="#0b1020">
  <title>Estacionamento Unifan</title>

  <style>
    :root {
      color-scheme: dark;
      --fundo: #0b1020;
      --borda: rgba(148, 163, 184, 0.14);
      --texto: #edf3ff;
      --suave: #91a0ba;
      --verde: #35d39a;
      --vermelho: #ff647c;
      --amarelo: #ffc857;
    }

    * {
      box-sizing: border-box;
    }

    body {
      margin: 0;
      min-height: 100vh;
      background:
        radial-gradient(ellipse at 15% 0%, rgba(80, 110, 190, .17), transparent 36%),
        radial-gradient(ellipse at 100% 10%, rgba(41, 194, 147, .09), transparent 28%),
        var(--fundo);
      color: var(--texto);
      font-family: Inter, ui-sans-serif, system-ui, -apple-system,
                   BlinkMacSystemFont, "Segoe UI", sans-serif;
    }

    .container {
      width: min(1100px, calc(100% - 32px));
      margin: 0 auto;
      padding: 30px 0 40px;
    }

    header {
      display: flex;
      justify-content: center;
      align-items: center;
      margin-bottom: 26px;
      text-align: center;
    }

    h1 {
      margin: 0;
      font-size: clamp(1.35rem, 4vw, 1.9rem);
      letter-spacing: -0.04em;
    }

    .grade-resumo {
      display: grid;
      grid-template-columns: repeat(3, 1fr);
      gap: 14px;
      margin-bottom: 18px;
    }

    .cartao {
      border: 1px solid var(--borda);
      border-radius: 20px;
      background: linear-gradient(145deg, rgba(23, 34, 56, .96), rgba(18, 26, 44, .96));
      box-shadow: 0 12px 35px rgba(0, 0, 0, .16);
    }

    .resumo {
      padding: 20px;
      min-height: 132px;
    }

    .rotulo {
      color: var(--suave);
      font-size: .88rem;
    }

    .rotulo-centralizado {
      text-align: center;
    }

    .numero {
      margin-top: 13px;
      font-size: 2.3rem;
      font-weight: 750;
      letter-spacing: -0.06em;
    }

    .unidade {
      margin-left: 6px;
      color: var(--suave);
      font-size: .95rem;
      font-weight: 500;
      letter-spacing: 0;
    }

    .estado-cancela {
      display: flex;
      justify-content: center;
      align-items: center;
      gap: 9px;
      margin-top: 17px;
      font-size: 1.2rem;
      font-weight: 700;
    }

    .estado-cancela.aberta {
      color: var(--verde);
    }

    .estado-cancela.fechada {
      color: var(--vermelho);
    }

    .mini-ponto {
      width: 11px;
      height: 11px;
      border-radius: 50%;
      background: currentColor;
      box-shadow: 0 0 14px currentColor;
    }

    .secao {
      padding: 21px;
      margin-top: 16px;
    }

    .titulo-secao {
      display: flex;
      justify-content: center;
      align-items: baseline;
      gap: 12px;
      margin-bottom: 17px;
      text-align: center;
    }

    h2 {
      margin: 0;
      font-size: 1.08rem;
      letter-spacing: -0.02em;
    }

    .grade-vagas {
      display: grid;
      grid-template-columns: repeat(4, 1fr);
      gap: 12px;
    }

    .vaga {
      min-height: 110px;
      display: flex;
      flex-direction: column;
      justify-content: space-between;
      padding: 15px;
      border: 1px solid var(--borda);
      border-radius: 16px;
      background: rgba(11, 16, 32, .45);
      transition: transform .18s ease, border-color .18s ease;
    }

    .vaga:hover {
      transform: translateY(-2px);
    }

    .vaga.livre {
      border-color: rgba(53, 211, 154, .25);
      background: linear-gradient(145deg, rgba(53, 211, 154, .10), rgba(11, 16, 32, .4));
    }

    .vaga.ocupada {
      border-color: rgba(255, 100, 124, .25);
      background: linear-gradient(145deg, rgba(255, 100, 124, .10), rgba(11, 16, 32, .4));
    }

    .vaga-nome {
      color: var(--suave);
      font-size: .85rem;
    }

    .vaga-estado {
      font-size: 1.03rem;
      font-weight: 750;
    }

    .vaga.livre .vaga-estado {
      color: var(--verde);
    }

    .vaga.ocupada .vaga-estado {
      color: var(--vermelho);
    }

    .grade-sensores {
      display: grid;
      grid-template-columns: 1fr 1fr;
      gap: 12px;
    }

    .sensor {
      display: flex;
      justify-content: space-between;
      align-items: center;
      gap: 12px;
      padding: 15px;
      border: 1px solid var(--borda);
      border-radius: 14px;
      background: rgba(11, 16, 32, .4);
    }

    .sensor-nome {
      color: var(--suave);
    }

    .sensor-estado {
      font-size: .88rem;
      font-weight: 700;
      color: var(--verde);
      text-align: right;
    }

    .sensor-estado.detectado {
      color: var(--amarelo);
    }

    @media (max-width: 700px) {
      .grade-resumo {
        grid-template-columns: 1fr 1fr;
      }

      .grade-resumo .resumo:last-child {
        grid-column: 1 / -1;
        min-height: 110px;
      }

      .grade-vagas {
        grid-template-columns: repeat(2, 1fr);
      }
    }

    @media (max-width: 450px) {
      .container {
        width: min(100% - 22px, 1100px);
        padding-top: 20px;
      }

      .resumo {
        padding: 16px;
        min-height: 118px;
      }

      .numero {
        font-size: 2rem;
      }

      .secao {
        padding: 16px;
      }

      .grade-sensores {
        grid-template-columns: 1fr;
      }
    }
  </style>
</head>

<body>
  <main class="container">
    <header>
      <h1>Estacionamento Unifan</h1>
    </header>

    <section class="grade-resumo">
      <article class="cartao resumo">
        <div class="rotulo">Vagas disponíveis</div>
        <div class="numero">
          <span id="livres">—</span> de 4
        </div>
      </article>

      <article class="cartao resumo">
        <div class="rotulo">Vagas ocupadas</div>
        <div class="numero">
          <span id="ocupadas">—</span>
          <span class="unidade">veículos</span>
        </div>
      </article>

      <article class="cartao resumo">
        <div class="rotulo rotulo-centralizado">
          Alavanca do estacionamento
        </div>
        <div id="cancela" class="estado-cancela">
          <span class="mini-ponto"></span>
          <span id="textoCancela">—</span>
        </div>
      </article>
    </section>

    <section class="cartao secao">
      <div class="titulo-secao">
        <h2>Vagas do Estacionamento</h2>
      </div>

      <div class="grade-vagas">
        <article id="vaga1" class="vaga">
          <span class="vaga-nome">Vaga 01</span>
          <span class="vaga-estado">—</span>
        </article>
        <article id="vaga2" class="vaga">
          <span class="vaga-nome">Vaga 02</span>
          <span class="vaga-estado">—</span>
        </article>
        <article id="vaga3" class="vaga">
          <span class="vaga-nome">Vaga 03</span>
          <span class="vaga-estado">—</span>
        </article>
        <article id="vaga4" class="vaga">
          <span class="vaga-nome">Vaga 04</span>
          <span class="vaga-estado">—</span>
        </article>
      </div>
    </section>

    <section class="cartao secao">
      <div class="titulo-secao">
        <h2>Movimentação no Estacionamento</h2>
      </div>

      <div class="grade-sensores">
        <div class="sensor">
          <span class="sensor-nome">Entrada</span>
          <span id="entrada" class="sensor-estado">—</span>
        </div>
        <div class="sensor">
          <span class="sensor-nome">Saída</span>
          <span id="saida" class="sensor-estado">—</span>
        </div>
      </div>
    </section>
  </main>

  <script>
    function mostrarVaga(id, ocupada) {
      const elemento = document.getElementById(id);
      elemento.className = 'vaga ' + (ocupada ? 'ocupada' : 'livre');
      elemento.querySelector('.vaga-estado').textContent =
        ocupada ? 'OCUPADA' : 'LIVRE';
    }

    function mostrarSensor(id, detectado) {
      const elemento = document.getElementById(id);
      elemento.textContent =
        detectado ? 'VEÍCULO DETECTADO' : 'LIVRE';
      elemento.className =
        'sensor-estado' + (detectado ? ' detectado' : '');
    }

    async function atualizar() {
      try {
        const resposta = await fetch('/estado', { cache: 'no-store' });

        if (!resposta.ok) {
          throw new Error('Falha na resposta');
        }

        const dados = await resposta.json();

        document.getElementById('livres').textContent =
          dados.vagasLivres;
        document.getElementById('ocupadas').textContent =
          dados.vagasOcupadas;

        const cancela = document.getElementById('cancela');
        cancela.className =
          'estado-cancela ' +
          (dados.cancelaAberta ? 'aberta' : 'fechada');

        document.getElementById('textoCancela').textContent =
          dados.cancelaAberta ? 'ABERTA' : 'FECHADA';

        mostrarVaga('vaga1', dados.vaga1Ocupada);
        mostrarVaga('vaga2', dados.vaga2Ocupada);
        mostrarVaga('vaga3', dados.vaga3Ocupada);
        mostrarVaga('vaga4', dados.vaga4Ocupada);

        mostrarSensor('entrada', dados.entradaDetectada);
        mostrarSensor('saida', dados.saidaDetectada);
      } catch (erro) {
        console.error('Não foi possível atualizar os dados:', erro);
      }
    }

    atualizar();
    setInterval(atualizar, 500);
  </script>
</body>
</html>
)rawliteral";


// função de cada sensor

bool sensorDetectou(int pino) {
  // Sensores configurados para detectar com LOW.
  return digitalRead(pino) == LOW;
}

void atualizarEstadosSensores() {
  entradaDetectada = sensorDetectou(SENSOR_ENTRADA);
  saidaDetectada = sensorDetectou(SENSOR_SAIDA);

  vaga1Ocupada = sensorDetectou(SENSOR_VAGA_1);
  vaga2Ocupada = sensorDetectou(SENSOR_VAGA_2);
  vaga3Ocupada = sensorDetectou(SENSOR_VAGA_3);
  vaga4Ocupada = sensorDetectou(SENSOR_VAGA_4);
}

int contarVagasOcupadas() {
  return (vaga1Ocupada ? 1 : 0) +
         (vaga2Ocupada ? 1 : 0) +
         (vaga3Ocupada ? 1 : 0) +
         (vaga4Ocupada ? 1 : 0);
}

int contarVagasLivres() {
  return 4 - contarVagasOcupadas();
}


// Servidor web


void configurarServidorWeb() {
  servidor.on("/", HTTP_GET, []() {
    servidor.send_P(200, "text/html; charset=utf-8", paginaHTML);
  });

  servidor.on("/estado", HTTP_GET, []() {
    String json = "{";

    json += "\"entradaDetectada\":";
    json += entradaDetectada ? "true" : "false";

    json += ",\"saidaDetectada\":";
    json += saidaDetectada ? "true" : "false";

    json += ",\"vaga1Ocupada\":";
    json += vaga1Ocupada ? "true" : "false";

    json += ",\"vaga2Ocupada\":";
    json += vaga2Ocupada ? "true" : "false";

    json += ",\"vaga3Ocupada\":";
    json += vaga3Ocupada ? "true" : "false";

    json += ",\"vaga4Ocupada\":";
    json += vaga4Ocupada ? "true" : "false";

    json += ",\"vagasOcupadas\":";
    json += contarVagasOcupadas();

    json += ",\"vagasLivres\":";
    json += contarVagasLivres();

    json += ",\"cancelaAberta\":";
    json += cancelaAberta ? "true" : "false";

    json += "}";

    servidor.sendHeader("Cache-Control", "no-store");
    servidor.send(200, "application/json", json);
  });

  servidor.begin();
  Serial.println("Servidor web iniciado.");
}


// LCD

void limparLinhaLCD(int linha) {
  lcd.setCursor(0, linha);
  lcd.print("                ");
}

void atualizarLCD() {
  int vagasOcupadas = contarVagasOcupadas();
  int vagasLivres = 4 - vagasOcupadas;

  limparLinhaLCD(0);
  lcd.setCursor(0, 0);
  lcd.print("Livres:");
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
  } else if (entradaDetectada && vagasLivres == 0) {
    lcd.print("Sem vagas livres!");
  } else {
    lcd.print("Cancela fechada");
  }
}


// Controle da alavanca 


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


// Monitor serial 


void mostrarStatusSerial() {
  Serial.println();
  Serial.println("----------------------------");

  Serial.print("Entrada: ");
  Serial.println(entradaDetectada ? "VEICULO DETECTADO" : "LIVRE");

  Serial.print("Saida: ");
  Serial.println(saidaDetectada ? "VEICULO DETECTADO" : "LIVRE");

  Serial.print("Vagas ocupadas: ");
  Serial.println(contarVagasOcupadas());

  Serial.print("Vagas livres: ");
  Serial.println(contarVagasLivres());

  Serial.print("Cancela: ");
  Serial.println(cancelaAberta ? "ABERTA" : "FECHADA");

  Serial.println("----------------------------");
}

// Configuração inicial 

void setup() {
  Serial.begin(115200);

  pinMode(SENSOR_ENTRADA, INPUT);
  pinMode(SENSOR_SAIDA, INPUT);

  pinMode(SENSOR_VAGA_1, INPUT);
  pinMode(SENSOR_VAGA_2, INPUT);
  pinMode(SENSOR_VAGA_3, INPUT);
  pinMode(SENSOR_VAGA_4, INPUT);

  Wire.begin(SDA_LCD, SCL_LCD);

  lcd.init();
  lcd.backlight();
  lcd.clear();
  lcd.setCursor(0, 0);
  lcd.print("Estacionamento");
  lcd.setCursor(0, 1);
  lcd.print("Conectando WiFi");

  WiFi.mode(WIFI_STA);
  WiFi.begin(NOME_WIFI, SENHA_WIFI);

  Serial.print("Conectando ao Wi-Fi");

  while (WiFi.status() != WL_CONNECTED) {
    delay(500);
    Serial.print(".");
  }

  Serial.println();
  Serial.print("Conectado. IP: http://");
  Serial.println(WiFi.localIP());

  configurarServidorWeb();

  cancela.setPeriodHertz(50);
  cancela.attach(PINO_SERVO, 500, 2400);
  cancela.write(ANGULO_FECHADA);

  cancelaAberta = false;
  motivoAtual = NENHUM;

  atualizarEstadosSensores();
  atualizarLCD();

  Serial.println("Sistema iniciado.");
}


// Loop principal 

void loop() {
  servidor.handleClient();

  if (millis() - ultimaLeitura < INTERVALO_LEITURA) {
    return;
  }

  ultimaLeitura = millis();
  atualizarEstadosSensores();

  int vagasLivres = contarVagasLivres();

  // Entrada: só vai abrir se houver alguma vaga livre
  if (!cancelaAberta && entradaDetectada) {
    if (vagasLivres > 0) {
      abrirCancela(ABERTURA_ENTRADA);
    } else if (millis() - ultimaMensagemSerial >= 2000) {
      Serial.println(" Sem vagas livres!");
      ultimaMensagemSerial = millis();
    }
  }

  // Saída: abre independentemente das vagas disponíveis.
  if (!cancelaAberta && saidaDetectada) {
    abrirCancela(ABERTURA_SAIDA);
  }

  // Fecha quando o sensor correspondente libera e passou o tempo mínimo.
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

  if (millis() - ultimaAtualizacaoLCD >= INTERVALO_LCD) {
    ultimaAtualizacaoLCD = millis();
    atualizarLCD();
  }

  if (millis() - ultimaMensagemSerial >= INTERVALO_SERIAL) {
    ultimaMensagemSerial = millis();
    mostrarStatusSerial();
  }
}