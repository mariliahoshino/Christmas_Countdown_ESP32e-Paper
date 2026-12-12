#include <Arduino.h>
#include <WiFi.h>
#include <time.h>
#include "GxEPD2_BW.h" // Certifique-se de instalar a biblioteca GxEPD2
#include <Fonts/FreeMonoBold9pt7b.h>

// --- CONFIGURAÇÕES DO WI-FI ---
const char* ssid     = "Wifi";
const char* password = "Password";

// --- CONFIGURAÇÃO DE TIMEZONE ---
// No Brasil (UTC-3), o offset é -3 horas * 3600 segundos = -10800
const long  gmtOffset_sec = -10800;
const int   daylightOffset_sec = 0; // Ajuste se houver horário de verão

// --- DEFINIÇÃO DOS PINOS DA TELA (Waveshare ESP32-S3 e-Paper 1.54") ---
#define EPD_CS    11
#define EPD_DC    10
#define EPD_RST   9
#define EPD_BUSY  8
#define EPD_SCK   12
#define EPD_MOSI  13
#define EPD_PWR   6

// Pino que mantém a energia da bateria ligada na Waveshare ESP32-S3-ePaper-1.54 V2
#define BAT_PWR_EN 17  //pino ativa transtistor para ligar pela bateria
#define BUT_PWR_EN 18  //pino ativa transtistor para ligar

#define BAT_ADC_PIN 4  //pino de leitura da bateria

// Instancia o display de 1.54" (Driver GDEH0154D67 ou compatível com a Waveshare 1.54)
GxEPD2_BW<GxEPD2_154_D67, GxEPD2_154_D67::HEIGHT> display(GxEPD2_154_D67(EPD_CS, EPD_DC, EPD_RST, EPD_BUSY));

// --- ALVO DA CONTAGEM REGRESSIVA ---
int target_month = 12; // Dezembro (Para Ano Novo mude para 1)
int target_day   = 25; // Natal    (Para Ano Novo mude para 1)


float lerTensaoBateria() {
  long soma = 0;
  for (int i = 0; i < 10; i++) {
    soma += analogReadMilliVolts(BAT_ADC_PIN);
    delay(5);
  }
  float mv_pino = soma / 10.0;
  // O divisor de tensão da placa Waveshare divide a tensão por 2
  float tensao = (mv_pino * 2.0) / 1000.0;
  return tensao;
}

void setup() {
  // PRIMEIRA COISA NO SETUP: Trava a alimentação da bateria
  gpio_hold_dis((gpio_num_t)BAT_PWR_EN);
  pinMode(BAT_PWR_EN, OUTPUT);
  digitalWrite(BAT_PWR_EN, HIGH);

  Serial.begin(115200);
  // Liga a energia do display e-Paper (essencial nesta placa v2)------2026 11 14
  pinMode(EPD_PWR, OUTPUT);
  digitalWrite(EPD_PWR, LOW);
  delay(100);

  // Inicializa o barramento SPI com os pinos dedicados----------------
  SPI.begin(EPD_SCK, -1, EPD_MOSI, EPD_CS);
  
  // Inicializa o e-paper
  display.init(115200, true, 2, false);
  
  // Conecta ao Wi-Fi
  Serial.print("Conectando ao Wi-Fi");
  WiFi.begin(ssid, password);
  while (WiFi.status() != WL_CONNECTED) {
    delay(500);
    Serial.print(".");
  }
  Serial.println("\nConectado!");

  // Configura e sincroniza o tempo via servidores NTP
  configTime(gmtOffset_sec, daylightOffset_sec, "pool.ntp.org", "time.nist.gov");
  
  struct tm timeinfo;
  if(!getLocalTime(&timeinfo, 10000)){
    Serial.println("Erro ao obter o horário via NTP");
    return;
  }
  
  // Desconecta o Wi-Fi para economizar bateria
  WiFi.disconnect(true);
  WiFi.mode(WIFI_OFF);

  // --- CÁLCULO DOS DIAS RESTANTES ---
  // Tempo atual
  time_t now = time(nullptr);
  //struct tm timeinfo = *localtime(&now);  ////////////
  
    struct tm target_time = timeinfo;
  // Se a data já passou neste ano, calcula para o ano seguinte
  //time_t target = mktime(&target_time);-------

  // Tempo do Alvo (Natal/Ano Novo)
  /////////////struct tm target_time = *localtime(&now);
  //struct tm target_time = timeinfo;
  target_time.tm_mon = target_month - 1; // tm_mon vai de 0 a 11
  target_time.tm_mday = target_day;
  target_time.tm_hour = 0;
  target_time.tm_min = 0;
  target_time.tm_sec = 0;

  time_t target = mktime(&target_time);

  // 2. SE JÁ PASSOU DO NATAL: Muda o alvo para o Ano Novo!
  if (target < now) {
    target_month = 1; // Janeiro
    target_day   = 1; // Dia 1º

    // Reconfigura a estrutura para o Ano Novo
    target_time.tm_mon = target_month - 1;
    target_time.tm_mday = target_day;
    
    // Como o Ano Novo já é no ano seguinte, avançamos o tm_year em +1
    target_time.tm_year += 1; 
    
    // Recalcula o target com a nova data do Ano Novo
    target = mktime(&target_time);
  }

  // Diferença em segundos convertida para dias
  int dias_restantes = ceil(difftime(target, now) / 86400.0);

  // --- DESENHAR NA TELA E-PAPER ---
  display.setRotation(0); // Ajuste a rotação se necessário (0 a 3)
  display.setFullWindow();
  display.firstPage();
  
  do {
    display.fillScreen(GxEPD_WHITE);
    
    // Configuração do texto de cabeçalho
    display.setTextColor(GxEPD_BLACK);
    display.setTextSize(2);
    display.setCursor(10, 30);
    display.print("FALTA(M):");

    // Mostra o número grande de dias
    display.setTextSize(6);
    display.setCursor(45, 70);
    display.print(dias_restantes);

    // Texto de rodapé
    display.setTextSize(2);
    display.setCursor(10, 140);
    if (target_month == 12) {
      display.print("DIAS PARA O \n NATAL");
    } else {
      display.print("DIAS PARA O \n ANO NOVO");
    }

    float vbat = lerTensaoBateria();
    Serial.printf("Tensao da bateria: %.2f V\n", vbat);

    // Se a bateria estiver abaixo de 3.55V (aprox. 20%), exibe um aviso discreto no rodapé
      display.setTextSize(1);
      display.setCursor(120, 10); // Posição bem pequeno na borda superior
      display.print("BAT:");
      display.print(vbat);
      display.print("V");
    if (vbat < 3.55) {
      display.setTextSize(2);
      display.setCursor(10, 180); // Posição bem na borda inferior
      display.print("BATERIA FRACA");
    }

    
  } while (display.nextPage());

  //desliga o display
  display.hibernate();
  // Calcula quantos segundos já se passaram hoje desde 00:00
  long segundos_hoje = (timeinfo.tm_hour * 3600L) + (timeinfo.tm_min * 60L) + timeinfo.tm_sec;

  // Calcula quanto falta para 00:00:10 do dia seguinte (86400s = 24h)
  uint64_t segundos_ate_meia_noite = (86400L - segundos_hoje) + 10;

  Serial.printf("Dormindo por %llu segundos ate a proxima meia-noite...\n", segundos_ate_meia_noite);

    // Mantém o pino 17 em HIGH mesmo durante o Deep Sleep //////////////////////2026 11 18
  gpio_hold_en((gpio_num_t)BAT_PWR_EN);
  gpio_deep_sleep_hold_en();

  delay(1000);
  // Coloca o ESP32-S3 em modo Deep Sleep por 24 horas (em microsegundos)
  // Assim ele só atualiza a tela uma vez por dia e a bateria dura meses!
  esp_sleep_enable_timer_wakeup(segundos_ate_meia_noite * 1000000ULL);
  //esp_sleep_enable_timer_wakeup( 30ULL * 1000000ULL);
  //2026 11 14
  //esp_sleep_enable_timer_wakeup(24ULL * 60ULL * 60ULL * 1000000ULL);
  delay(200);
  esp_deep_sleep_start();
}

void loop() {
  // O loop fica vazio porque o Deep Sleep reinicia o setup toda vez que o chip acorda.
}
