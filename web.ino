#include <ESP8266WiFi.h>
#include <ESP8266WebServer.h>
#include <WebSocketsServer.h>

const char* ssid = "SATZ"; 
const char* password = "robotbysatz";

ESP8266WebServer server(80);
WebSocketsServer webSocket = WebSocketsServer(81);

// --- KODE HTML, CSS & UI (VERSI KOMPAK UNTUK MOBILE LANDSCAPE) ---
const char index_html[] PROGMEM = R"rawliteral(
<!DOCTYPE html>
<html lang="id">
<head>
  <meta charset="UTF-8">
  <meta name="viewport" content="width=device-width, initial-scale=1.0, maximum-scale=1.0, user-scalable=no">
  <title>Advanced Robot Controller</title>
  <style>
    * { box-sizing: border-box; font-family: sans-serif; user-select: none; -webkit-tap-highlight-color: transparent; }
    body { margin: 0; background-color: #111827; color: white; height: 100vh; width: 100vw; overflow: hidden; touch-action: none; }
    
    #landscape-warning { display: none; background-color: #111827; position: fixed; inset: 0; z-index: 50; flex-direction: column; align-items: center; justify-content: center; text-align: center; padding: 24px; }
    @media (orientation: portrait) { #landscape-warning { display: flex; } #main-controller { display: none !important; } }

    #main-controller { display: flex; height: 100%; width: 100%; }
    .half { width: 50%; height: 100%; display: flex; align-items: center; justify-content: center; padding: 10px; }
    .left-half { border-right: 1px solid #374151; }
    .right-half { flex-direction: column; gap: 12px; }
    
    /* Grid untuk D-PAD Kiri (Diperkecil) */
    .d-pad { display: grid; grid-template-columns: 60px 60px 60px; grid-template-rows: 60px 60px 60px; gap: 8px; }
    .btn-w { grid-column: 2; grid-row: 1; }
    .btn-a { grid-column: 1; grid-row: 2; }
    .btn-d { grid-column: 3; grid-row: 2; }
    .btn-s { grid-column: 2; grid-row: 3; }

    /* Info Panel Jarak (Lebih tipis) */
    #info-panel { width: 100%; max-width: 240px; padding: 8px; background-color: #1f2937; border-radius: 8px; text-align: center; box-shadow: 0 4px 6px rgba(0,0,0,0.3); transition: background-color 0.3s; }
    #info-panel h2 { margin: 0 0 2px 0; font-size: 18px; font-weight: bold; }
    #info-panel p { margin: 0; font-size: 12px; font-weight: bold; color: white; }

    /* Container untuk Servo Kanan */
    .servo-container { display: flex; flex-direction: column; gap: 8px; width: 100%; max-width: 240px; }
    .servo-row { display: flex; gap: 8px; width: 100%; }
    
    /* Gaya Umum Tombol (Lebih kecil) */
    .control-btn {
      flex: 1; color: white; border: none; border-radius: 8px; border-bottom: 3px solid #030712; 
      box-shadow: 0 4px 6px rgba(0,0,0,0.3); display: flex; flex-direction: column; 
      align-items: center; justify-content: center; transition: all 0.1s; cursor: pointer; background-color: #1f2937; height: 55px;
    }
    /* Khusus D-Pad tidak pakai flex:1 karena ada di dalam Grid */
    .d-pad .control-btn { width: 100%; height: 100%; }

    .control-btn span.icon { font-size: 20px; font-weight: bold; }
    .control-btn span.label { font-size: 9px; color: #d1d5db; margin-top: 2px; letter-spacing: 0.5px;}
    
    /* Efek Ditekan & Warna Khusus */
    .control-btn.active { transform: translateY(3px); border-bottom: 0px solid transparent; }
    .btn-gerak.active { background-color: #2563eb; } /* Biru untuk roda */
    .btn-tali { background-color: #059669; }         /* Hijau untuk tali */
    .btn-tali.active { background-color: #10b981; }
    .btn-capit { background-color: #7c3aed; }        /* Ungu untuk capit */
    .btn-capit.active { background-color: #8b5cf6; }

    svg { width: 50px; height: 50px; color: #3b82f6; margin-bottom: 10px; animation: pulse 2s infinite; }
    @keyframes pulse { 0%, 100% { opacity: 1; } 50% { opacity: .5; } }
  </style>
</head>
<body>

  <!-- Layar Peringatan Portrait -->
  <div id="landscape-warning">
    <svg fill="none" stroke="currentColor" viewBox="0 0 24 24"><path stroke-linecap="round" stroke-linejoin="round" stroke-width="2" d="M12 18h.01M8 21h8a2 2 0 002-2V5a2 2 0 00-2-2H8a2 2 0 00-2 2v14a2 2 0 002 2z"></path></svg>
    <h1 style="font-size:18px; margin-top:0;">Putar HP Anda</h1>
    <p style="color:#9ca3af; font-size: 14px;">Gunakan mode Landscape.</p>
  </div>

  <!-- Area Utama -->
  <div id="main-controller">
    
    <!-- KIRI: D-PAD ARAH -->
    <div class="half left-half">
      <div class="d-pad">
        <button class="control-btn btn-gerak btn-w" data-cmd="F"><span class="icon">▲</span><span class="label">MAJU</span></button>
        <button class="control-btn btn-gerak btn-a" data-cmd="L"><span class="icon">◀</span><span class="label">KIRI</span></button>
        <button class="control-btn btn-gerak btn-d" data-cmd="R"><span class="icon">▶</span><span class="label">KANAN</span></button>
        <button class="control-btn btn-gerak btn-s" data-cmd="B"><span class="icon">▼</span><span class="label">MUNDUR</span></button>
      </div>
    </div>

    <!-- KANAN: TELEMETRI & SERVO -->
    <div class="half right-half">
      <!-- Panel Jarak -->
      <div id="info-panel">
        <h2><span id="dist-val">--</span> cm</h2>
        <p id="warning-text">✅ JALAN AMAN</p>
      </div>

      <!-- Tombol Servo -->
      <div class="servo-container">
        <!-- Baris 1: Tali -->
        <div class="servo-row">
          <button class="control-btn btn-tali" data-cmd="U">
            <span class="icon">▲</span><span class="label">TALI NAIK</span>
          </button>
          <button class="control-btn btn-tali" data-cmd="D">
            <span class="icon">▼</span><span class="label">TALI TURUN</span>
          </button>
        </div>
        <!-- Baris 2: Capit -->
        <div class="servo-row">
          <button class="control-btn btn-capit" data-cmd="C">
            <span class="icon">&gt;&lt;</span><span class="label">CAPIT</span>
          </button>
          <button class="control-btn btn-capit" data-cmd="O">
            <span class="icon">&lt;&gt;</span><span class="label">LEPAS</span>
          </button>
        </div>
      </div>
    </div>

  </div>

  <script>
    var gateway = `ws://${window.location.hostname}:81/`;
    var websocket;

    function initWebSocket() {
      websocket = new WebSocket(gateway);
      websocket.onclose = () => setTimeout(initWebSocket, 2000); 
      
      // MENERIMA DATA JARAK DARI WEMOS
      websocket.onmessage = function(event) {
        let jarak = parseInt(event.data);
        if(!isNaN(jarak) && jarak !== 999) {
           document.getElementById("dist-val").innerText = jarak;
           let panel = document.getElementById("info-panel");
           let text = document.getElementById("warning-text");

           if(jarak <= 10) {
              panel.style.backgroundColor = "#ef4444"; // Merah
              text.innerText = "🚨 KECELAKAAN! 🚨";
           } else if(jarak <= 20) {
              panel.style.backgroundColor = "#f59e0b"; // Oranye
              text.innerText = "⚠️ AWAS NABRAK!";
           } else {
              panel.style.backgroundColor = "#1f2937"; // Abu-abu gelap
              text.innerText = "✅ JALAN AMAN";
           }
        }
      };
    }
    
    initWebSocket(); 

    function sendCommand(cmd) {
      if (websocket && websocket.readyState == 1) {
        websocket.send(cmd);
      }
    }

    // Sistem Pencet Tombol
    const buttons = document.querySelectorAll('.control-btn');
    buttons.forEach(btn => {
      btn.addEventListener('pointerdown', (e) => {
        btn.classList.add('active');
        btn.releasePointerCapture(e.pointerId);
        sendCommand(btn.getAttribute('data-cmd'));
      });
      btn.addEventListener('pointerup', () => {
        btn.classList.remove('active');
        sendCommand('S'); // S = Stop semua gerakan
      });
      btn.addEventListener('pointerleave', () => {
        btn.classList.remove('active');
        sendCommand('S'); 
      });
    });
  </script>
</body>
</html>
)rawliteral";

void webSocketEvent(uint8_t num, WStype_t type, uint8_t * payload, size_t length) {
  if(type == WStype_TEXT) {
    char cmd = (char)payload[0];
    Serial.write(cmd); // Teruskan perintah ke Uno
  }
}

void setup() {
  Serial.begin(9600); 
  WiFi.softAP(ssid, password);
  server.on("/", []() { server.send(200, "text/html", index_html); });
  server.begin();
  webSocket.begin();
  webSocket.onEvent(webSocketEvent);
}

void loop() {
  webSocket.loop();
  server.handleClient();

  // BACA JARAK DARI UNO, KIRIM KE WEB
  if (Serial.available() > 0) {
    String data = Serial.readStringUntil('\n');
    data.trim(); 
    if (data.length() > 0) {
      webSocket.broadcastTXT(data); // Pancarkan data ke HP
    }
  }
}