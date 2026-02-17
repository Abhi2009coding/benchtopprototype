// Continuous ETT monitoring system (XIAO ESP32C3) - Thermistor + Web Dashboard + Buzzer + LED
#include <WiFi.h>
#include <WebServer.h>
#include <math.h>
// Enter your WiFi Credentials for the dashboard. This is required for the program to run.
const char* ssid = "<Your Wifi SSID>";
const char* password = "<Your Wifi Password>";


// Initializing PINs on XIAO ESP32C3. Make sure the PIN wiring matches the code
#define THERMISTOR_PIN A0
#define BUZZER_PIN D1
#define LED_PIN D3


// Initializing PINs on XIAO ESP32C3. Make sure the PIN wiring matches the code
#define SERIES_RESISTOR 10000
#define THERMISTOR_NOMINAL 10000 // Needs. Calibration. May change based on Thermistor 
#define TEMPERATURE_NOMINAL 25
#define B_COEFFICIENT 7670 // Value from the thermistor manufacturer
#define ADC_MAX 4095


// ALERT THRESHOLD IN CELSIUS
#define TEMP_THRESHOLD_C 1.0 // Alert threshold 


#define ALARM_DURATION_MS 5000 //Alert duration
#define ALARM_TOGGLE_MS 120


float previousTempC = 0.0;
bool firstReading = true;
bool buzzerAlerted = false;


WebServer server(80);


// Make sure alarm is not on
bool alarmRunning = false;
unsigned long alarmEndMs = 0;
unsigned long lastToggleMs = 0;
bool alarmOutputOn = false;


// Thermistor temperature reading 
float CtoF(float c) { return (c * 9.0f / 5.0f) + 32.0f; }


float adcToTempC(float adcValue) {
 if (adcValue <= 0.0f) adcValue = 1.0f;
 if (adcValue >= (ADC_MAX - 1)) adcValue = ADC_MAX - 1;


 float resistance = SERIES_RESISTOR / ((ADC_MAX / adcValue) - 1.0f);


 float steinhart = resistance / THERMISTOR_NOMINAL;
// Steinhart application
 steinhart = log(steinhart);
 steinhart /= B_COEFFICIENT;
 steinhart += 1.0f / (TEMPERATURE_NOMINAL + 273.15f);
 steinhart = 1.0f / steinhart;
 steinhart -= 273.15f;


 return steinhart;
}


// Convert ADC values to temperature
float readTemperatureC() {
 return adcToTempC(analogRead(THERMISTOR_PIN));
}


// Alerts - Turn alert on/off
void startAlarm() {
 alarmRunning = true;
 alarmEndMs = millis() + ALARM_DURATION_MS;
 lastToggleMs = 0;
 alarmOutputOn = false;
}


void updateAlarm() {
 if (!alarmRunning) return;
 unsigned long now = millis();


 if ((long)(now - alarmEndMs) >= 0) {
   alarmRunning = false;
   digitalWrite(BUZZER_PIN, LOW);
   digitalWrite(LED_PIN, LOW);
   return;
 }


 if (lastToggleMs == 0 || (now - lastToggleMs) >= ALARM_TOGGLE_MS) {
   lastToggleMs = now;
   alarmOutputOn = !alarmOutputOn;
   digitalWrite(BUZZER_PIN, alarmOutputOn);
   digitalWrite(LED_PIN, alarmOutputOn);
 }
}


//  Core algorithm to set the alarm on/off
void handleData() {
 float tempC = readTemperatureC();
 float tempF = CtoF(tempC);


 if (firstReading) {
   previousTempC = tempC;
   firstReading = false;
 }
// Measure change in temperature
 float changeC = tempC - previousTempC;


 bool deep = (changeC >= TEMP_THRESHOLD_C);
 bool shallow = (changeC <= -TEMP_THRESHOLD_C);
// Boolean to determine deep vs shallow
 bool trigger = deep || shallow;


 if (trigger && !buzzerAlerted && !alarmRunning) {
   buzzerAlerted = true;
   startAlarm();
 }
 if (!trigger) buzzerAlerted = false;


 previousTempC = tempC;


 String type = "none";
 if (deep) type = "deep";
 else if (shallow) type = "shallow";


 String json = "{";
 json += "\"tempC\":" + String(tempC, 2) + ",";
 json += "\"tempF\":" + String(tempF, 2) + ",";
 json += "\"changeC\":" + String(changeC, 2) + ",";
 json += "\"alert\":" + String((trigger || alarmRunning) ? "true" : "false") + ",";
 json += "\"alertType\":\"" + type + "\"}";
 server.send(200, "application/json", json);
}


// Digital display rendering
void handleRoot() {
 float tempC = readTemperatureC();
 float tempF = CtoF(tempC);


 String html = "<!DOCTYPE html><html><head>";
 html += "<meta charset='UTF-8'>";
 html += "<meta name='viewport' content='width=device-width, initial-scale=1'>";
 html += "<title>Continous ETT Monitoring System</title>";
 html += "<script src='https://cdn.jsdelivr.net/npm/chart.js'></script>";


 html += "<style>";
 html += "body{font-family:Arial;text-align:center;margin:10px;background:#f0f0f0;}";
 html += ".container{background:white;padding:18px;border-radius:10px;max-width:800px;margin:auto;}";
 html += ".temp{font-size:46px;font-weight:bold;margin:12px 0;}";
 html += ".label{font-size:16px;margin:4px 0;color:#666;}";
 html += ".delta{font-size:16px;margin:6px 0;color:#333;}";
 html += ".alert{background:#ff4444;color:white;padding:18px;border-radius:5px;font-size:30px;margin:12px 0;}";
 html += ".normal{background:#44ff44;color:white;padding:14px;border-radius:5px;font-size:18px;margin:12px 0;}";
 html += ".chart-container{margin:18px 0;height:260px;}";
 html += "</style>";


 html += "<script>";
 html += "let tempData=[],timeData=[],chart,start=Date.now();";
 html += "async function update(){";
 html += "  let r=await fetch('/data');";
 html += "  let d=await r.json();";


 // Using this avoid junk characters
 html += "  document.getElementById('c').innerHTML=d.tempC.toFixed(2)+' &deg;C';";
 html += "  document.getElementById('f').innerHTML=d.tempF.toFixed(2)+' &deg;F';";


 html += "  let sign=(d.changeC>=0?'+':'');";
 html += "  document.getElementById('dc').innerHTML=sign + d.changeC.toFixed(2) + ' &deg;C';";


 html += "  if(d.alert){";
 html += "    if(d.alertType=='deep')document.getElementById('alert').innerText='Tube too deep';";
 html += "    else if(d.alertType=='shallow')document.getElementById('alert').innerText='Tube too shallow';";
 html += "    else document.getElementById('alert').innerText='Verify Tube Position';";
 html += "    document.getElementById('alert').style.display='block';";
 html += "    document.getElementById('ok').style.display='none';";
 html += "  } else {";
 html += "    document.getElementById('alert').style.display='none';";
 html += "    document.getElementById('ok').style.display='block';";
 html += "  }";


 html += "  let t=Math.floor((Date.now()-start)/1000);";
 html += "  tempData.push(d.tempC);";
 html += "  timeData.push(t);";
 html += "  if(tempData.length>50){tempData.shift();timeData.shift();}";
 html += "  chart.update();";
 html += "}";


 html += "window.onload=function(){";
 html += "  const ctx=document.getElementById('chart').getContext('2d');";
 html += "  chart=new Chart(ctx,{";
 html += "    type:'line',";
 html += "    data:{labels:timeData,datasets:[{";
 html += "      label:'Temperature (&deg;C)',";
 html += "      data:tempData,";
 html += "      borderColor:'rgb(75,192,192)',";
 html += "      backgroundColor:'rgba(75,192,192,0.2)',";
 html += "      fill:true,";
 html += "      tension:0.3";
 html += "    }]},";
 html += "    options:{responsive:true,maintainAspectRatio:false}";
 html += "  });";
 html += "  update();";
 html += "  setInterval(update,2000);";
 html += "};";
 html += "</script>";


 html += "</head><body><div class='container'>";
 html += "<h1 style='margin:6px 0 10px 0;font-size:22px;'>Continous ETT Monitoring System</h1>";


 html += "<div class='temp'><span id='c'>" + String(tempC, 2) + " &deg;C</span></div>";
 html += "<div class='label'><span id='f'>" + String(tempF, 2) + " &deg;F</span></div>";


 html += "<div class='delta'><strong>&Delta;T:</strong> <span id='dc'>+0.00 &deg;C</span></div>";
 html += "<div class='label' style='margin-top:-2px;'>Alert Threshold: &plusmn;" + String(TEMP_THRESHOLD_C, 1) + " &deg;C</div>";


 html += "<div id='alert' class='alert' style='display:none'>Verify Tube Position</div>";
 html += "<div id='ok' class='normal'>Tube Secure</div>";


 // Removed \u00B0C junk by using HTML entity
 html += "<div class='label' style='margin-top:6px;'><strong>Temperature Trend (&deg;C)</strong></div>";
 html += "<div class='chart-container'><canvas id='chart'></canvas></div>";


 html += "</div></body></html>";


 server.send(200, "text/html", html);
}


// Start up
void setup() {
 Serial.begin(115200);


 pinMode(THERMISTOR_PIN, INPUT);
 pinMode(BUZZER_PIN, OUTPUT);
 pinMode(LED_PIN, OUTPUT);
 digitalWrite(BUZZER_PIN, LOW);
 digitalWrite(LED_PIN, LOW);


 
 analogSetAttenuation(ADC_11db);


 WiFi.mode(WIFI_STA);
 WiFi.begin(ssid, password);
 while (WiFi.status() != WL_CONNECTED) delay(500);


 server.on("/", handleRoot);
 server.on("/data", handleData);
 server.begin();


 // Startup beep/blink
 digitalWrite(BUZZER_PIN, HIGH);
 digitalWrite(LED_PIN, HIGH);
 delay(100);
 digitalWrite(BUZZER_PIN, LOW);
 digitalWrite(LED_PIN, LOW);
}


// Continuously read thermistor
void loop() {
 server.handleClient();
 updateAlarm();
}




