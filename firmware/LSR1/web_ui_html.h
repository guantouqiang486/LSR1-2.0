#pragma once
// Generated from web_ui.html — edit that file, then regenerate this header.
static const char WEB_UI_HTML[] PROGMEM = R"LSR1HTML(
<!doctype html>
<html lang="zh-CN">
<head>
<meta charset="utf-8">
<meta name="viewport" content="width=device-width, initial-scale=1">
<title>LSR1 · Web Hub</title>
<style>
  :root{
    color-scheme:dark;
    --bg:#07121e; --panel:#0e1b2b; --panel2:#0b1624; --line:#21374d;
    --text:#e7f1fb; --muted:#88a0b8; --faint:#58718a;
    --accent:#39d9c2; --accent2:#ffb454; --bad:#ff6b6b; --ok:#43d9a0;
  }
  *{box-sizing:border-box}
  html{min-height:100%}
  body{
    margin:0; min-height:100vh; color:var(--text);
    font-family:"Segoe UI","Microsoft YaHei",system-ui,-apple-system,sans-serif;
    background:
      radial-gradient(1100px 520px at 8% -10%, #173553 0%, transparent 62%),
      radial-gradient(800px 400px at 100% 0%, #173640 0%, transparent 55%),
      var(--bg);
  }
  code{font-family:Consolas,"Cascadia Mono",monospace}
  header{max-width:1320px;margin:0 auto;padding:24px 24px 0;display:flex;justify-content:space-between;align-items:center;gap:14px;flex-wrap:wrap}
  .brand{font-size:22px;font-weight:800;letter-spacing:.1em}
  .brand span{color:var(--accent)}
  .tagline{font-size:12px;color:var(--muted);margin-top:5px;letter-spacing:.03em}
  .conn{display:flex;align-items:center;gap:8px;background:#0d1a29;border:1px solid var(--line);
        padding:8px 14px;border-radius:999px;font-size:12px;color:var(--muted)}
  .conn .dot{width:8px;height:8px;border-radius:50%;background:var(--faint)}
  .conn.on{color:var(--text)} .conn.on .dot{background:var(--ok);box-shadow:0 0 13px var(--ok)}
  .conn.err .dot{background:var(--bad)}
  main{max-width:1320px;margin:20px auto 0;padding:0 24px 26px;display:grid;grid-template-columns:1.08fr .92fr;gap:20px;align-items:start}
  .panel{background:linear-gradient(180deg,rgba(17,36,56,.96),rgba(10,22,36,.96));
         border:1px solid var(--line);border-radius:22px;padding:21px;box-shadow:0 22px 50px rgba(0,0,0,.22)}
  .panel-head{display:flex;justify-content:space-between;align-items:flex-start;gap:12px;margin-bottom:15px}
  .eyebrow{display:block;font-size:10px;color:var(--accent);letter-spacing:.18em;font-weight:700}
  h1{font-size:26px;margin:4px 0 0;letter-spacing:.03em}
  .chip{font-size:12px;letter-spacing:.08em;font-weight:700;padding:7px 12px;border-radius:999px;
        border:1px solid var(--line);background:#0a1522;color:var(--muted);white-space:nowrap}
  .chip.ok{color:#062419;background:var(--ok);border-color:transparent}
  .chip.warn{color:#281b04;background:var(--accent2);border-color:transparent}
  .chip.bad{color:#2b0808;background:var(--bad);border-color:transparent}
  .chip.muted{color:var(--muted)}
  .hero{display:grid;grid-template-columns:1fr 1fr;gap:13px}
  .metric{background:var(--panel2);border:1px solid var(--line);border-radius:16px;padding:14px 15px 13px}
  .metric .label{font-size:12px;color:var(--muted);display:flex;justify-content:space-between;gap:8px}
  .metric .label span{color:var(--faint);font-size:10px;letter-spacing:.12em}
  .big{font-size:54px;font-weight:700;line-height:1.05;letter-spacing:-.02em;margin-top:8px;font-variant-numeric:tabular-nums}
  .big small{font-size:16px;color:var(--muted);font-weight:500;margin-left:5px;letter-spacing:0}
  #dist{color:var(--accent)} #l0{color:#fff}
  .sub{font-size:11px;color:var(--muted);margin-top:5px}
  .bar{height:10px;background:linear-gradient(90deg,#296fc6 0%,#32c6a7 49%,#ffb454 100%);
       border-radius:999px;margin-top:17px;position:relative}
  .bar .knob{position:absolute;top:-5px;width:4px;height:20px;border-radius:3px;background:#fff;
             box-shadow:0 0 0 2px #0b1624,0 0 14px rgba(255,255,255,.65);left:50%;transform:translateX(-50%)}
  .bar-ends{display:flex;justify-content:space-between;font-size:10px;color:var(--faint);margin-top:4px}
  .badges{display:flex;flex-wrap:wrap;gap:6px;margin:11px 0 2px}
  .badge{font-size:11px;line-height:1.35;padding:5px 9px;border:1px solid var(--line);border-radius:999px;
         background:#0a1726;color:var(--muted);white-space:nowrap}
  .badge.ok{color:#062419;background:var(--ok);border-color:transparent}
  .badge.warn{color:#281b04;background:var(--accent2);border-color:transparent}
  .badge.bad{color:#2b0808;background:var(--bad);border-color:transparent}
  .badge.off{color:var(--faint)}
  .stats{display:grid;grid-template-columns:repeat(4,1fr);gap:9px;margin:14px 0 17px}
  .stat{border:1px solid var(--line);border-radius:12px;background:#0a1726;padding:10px 11px;min-width:0}
  .stat b{display:block;font-size:17px;font-weight:600;white-space:nowrap;overflow:hidden;text-overflow:ellipsis;font-variant-numeric:tabular-nums}
  .stat small{display:block;color:var(--muted);font-size:10px;margin-top:3px;letter-spacing:.03em}
  .chart-box{margin-top:10px}
  .chart-title{font-size:12px;color:var(--muted);display:flex;justify-content:space-between;margin:0 2px 6px}
  .chart-title span{color:var(--faint);font-size:10px}
  canvas{display:block;width:100%;border:1px solid var(--line);border-radius:13px;background:#081321}
  #chartDist{height:210px} #chartL0{height:160px}
  .actions{display:grid;grid-template-columns:1.15fr 1fr .85fr;gap:8px;margin:0 0 16px}
  button{font:inherit;border:1px solid var(--line);border-radius:11px;background:#112438;color:var(--text);
         padding:10px 9px;font-size:13px;cursor:pointer;transition:.15s;white-space:nowrap}
  button:hover{border-color:#3a566e;background:#163149}
  button:active{transform:translateY(1px)}
  button.primary{font-weight:700;color:#06231e;background:var(--accent);border-color:transparent}
  button.primary:hover{background:#62e8d3}
  button.ghost{background:transparent;color:var(--muted)}
  .save-row{margin-top:17px;display:flex;gap:9px}
  button.big{flex:1;font-size:16px;padding:13px 12px}
  .ctl{display:block;margin:13px 0 15px}
  .ctl .row{display:flex;justify-content:space-between;align-items:baseline;gap:12px}
  .ctl .name{font-size:14px;font-weight:600}
  .ctl output{font-variant-numeric:tabular-nums;color:var(--accent);font-weight:700;font-size:14px;white-space:nowrap}
  .ctl small{display:block;color:var(--muted);font-size:11px;line-height:1.45;margin-top:3px}
  input[type=range]{width:100%;accent-color:var(--accent);margin:8px 0 0;height:22px}
  .switch{display:flex;justify-content:space-between;align-items:flex-start;gap:12px;margin:13px 0 15px;cursor:pointer}
  .switch .name{font-size:14px;font-weight:600}
  .switch small{display:block;color:var(--muted);font-size:11px;line-height:1.45;margin-top:3px}
  .switch input{accent-color:var(--accent);width:20px;height:20px;margin-top:2px;flex:none}
  .ctl input[type=text],.ctl input[type=number],.ctl input[type=password]{width:100%;background:#081321;border:1px solid var(--line);
    border-radius:9px;color:var(--text);padding:8px 10px;font:13px Consolas,"Cascadia Mono",monospace;margin-top:7px}
  .ctl input[type=text]:focus,.ctl input[type=number]:focus,.ctl input[type=password]:focus{outline:2px solid rgba(57,217,194,.4);border-color:var(--accent)}
  details{border-top:1px solid var(--line);margin-top:8px;padding-top:13px}
  summary{cursor:pointer;color:var(--accent2);font-weight:600;font-size:13px;user-select:none}
  summary::marker{color:var(--accent2)}
  .mini{font-size:11px;color:var(--muted);padding-top:8px}
  .mini.dirty{color:var(--accent2)}
  .footnote{color:var(--faint);font-size:11px;line-height:1.6;margin:15px 0 0}
  button:disabled{opacity:.45;cursor:wait}
  .wifi-actions{display:flex;gap:8px;flex-wrap:wrap;margin:13px 0 4px}
  .wifi-actions button{flex:1 1 120px}
  .wifi-list{display:grid;gap:6px;margin-top:8px;max-height:235px;overflow:auto}
  .wifi-item{display:flex;justify-content:space-between;align-items:center;gap:10px;width:100%;text-align:left;
             background:#0a1726;border:1px solid var(--line);border-radius:10px;padding:8px 11px;cursor:pointer}
  .wifi-item:hover{border-color:var(--accent);background:#10283b}
  .wifi-item .ssid{overflow:hidden;text-overflow:ellipsis;white-space:nowrap;font-weight:600;font-size:13px}
  .wifi-item .meta{color:var(--muted);font-size:10px;white-space:nowrap;flex:none}
  footer{max-width:1320px;margin:0 auto;padding:0 24px 30px;color:var(--faint);font-size:11px;line-height:1.7}
  footer code{color:var(--muted);background:#0c1a2a;padding:2px 6px;border-radius:5px}
  #toast{position:fixed;left:50%;bottom:28px;transform:translate(-50%,20px);opacity:0;pointer-events:none;
         background:#e7f1fb;color:#07121e;font-size:13px;font-weight:600;padding:10px 17px;border-radius:999px;
         transition:.25s;z-index:5;max-width:90vw;text-align:center}
  #toast.show{opacity:1;transform:translate(-50%,0)}
  @media (max-width:1000px){main{grid-template-columns:1fr}}
  @media (max-width:560px){
    header,main,footer{padding-left:14px;padding-right:14px}
    .hero{grid-template-columns:1fr}
    .stats{grid-template-columns:repeat(2,1fr)}
    .big{font-size:48px}
    .actions{grid-template-columns:1fr 1fr}
    .actions button:last-child{grid-column:1/-1}
    #chartDist{height:185px}
    .panel-head{gap:8px}
    .panel-head h1{font-size:25px;white-space:nowrap}
    .eyebrow{font-size:9px;letter-spacing:.1em;white-space:nowrap}
    .chip{font-size:10px;line-height:1.35;letter-spacing:0;padding:6px 8px;
          max-width:60%;white-space:normal;text-align:right}
  }
</style>
</head>
<body>
<header>
  <div>
    <div class="brand">LSR1 <span>WEB HUB</span></div>
    <div class="tagline">ESP32-S3 · 参数控制 / 距离监测 / TCode 实时状态</div>
    <div class="tagline" id="netHint">配置热点 LSR1-Hub · 192.168.4.1</div>
  </div>
  <div id="conn" class="conn"><span class="dot"></span><span id="connText">连接中…</span></div>
</header>

<main>
  <section class="panel">
    <div class="panel-head">
      <div><span class="eyebrow">LIVE TELEMETRY</span><h1>实时监测</h1></div>
      <span id="state" class="chip muted">WAIT</span>
    </div>

    <div class="hero">
      <div class="metric">
        <div class="label">距离 <span>DISTANCE</span></div>
        <div class="big"><span id="dist">--</span><small>mm</small></div>
        <div class="sub" id="distSub">等待目标…</div>
      </div>
      <div class="metric">
        <div class="label">L0 输出 <span>TCode</span></div>
        <div class="big"><span id="l0">----</span></div>
        <div class="bar"><div class="knob" id="knob"></div></div>
        <div class="bar-ends"><span>0 · 最小行程</span><span>→</span><span>9999 · 最大行程</span></div>
      </div>
    </div>

    <div class="stats">
      <div class="stat"><b id="zones">–</b><small>有效分区 / 16</small></div>
      <div class="stat"><b id="zero">–</b><small>最小行程 / 零位 mm</small></div>
      <div class="stat"><b id="age">–</b><small>目标更新龄 ms</small></div>
      <div class="stat"><b id="clients">–</b><small>热点已连设备数</small></div>
    </div>

    <div class="chart-box">
      <div class="chart-title">距离历史 <span>青色 = EMA 距离 · 虚线 = 零点 · 灰线 = 原始</span></div>
      <canvas id="chartDist"></canvas>
    </div>
    <div class="chart-box">
      <div class="chart-title">L0 历史 <span>0 – 9999</span></div>
      <canvas id="chartL0"></canvas>
    </div>
  </section>

  <section class="panel">
    <div class="panel-head">
      <div><span class="eyebrow">PARAMETERS</span><h1>参数调整</h1></div>
      <span id="dirty" class="mini">已同步</span>
    </div>

    <div class="actions">
      <button id="btnZero" class="primary">立即归零</button>
      <button id="btnPause">暂停 / 继续</button>
      <button id="btnDefaults" class="ghost">恢复默认</button>
    </div>

    <div id="primaryFields"></div>
    <details open>
      <summary>ToF 侦测速率 · 4×4</summary>
      <div class="badges">
        <span id="tofBadge" class="badge warn">ToF --</span>
      </div>
      <div id="tofFields"></div>
      <p class="footnote">分辨率固定为 4×4（16 分区）；速率可调 1–60 Hz，默认 30 Hz。保存后设备会重启测距并采用新速率，实际帧率显示在上方徽章。</p>
    </details>
    <details open>
      <summary>高级参数 · 点击展开 / 收起</summary>
      <div id="advFields"></div>
    </details>
    <details open>
      <summary>路由器 WiFi · 扫描并连接</summary>
      <div class="badges">
        <span id="wifiBadge" class="badge off">路由器：未配置</span>
        <span id="wifiRssi" class="badge off">配置热点 192.168.4.1</span>
      </div>
      <p class="footnote">ESP32-S3 只支持 2.4 GHz（不能扫描或连接 5 GHz 频段）。设备同时保留配置热点 <code>LSR1-Hub</code>，所以连接路由器后仍可用 <code>192.168.4.1</code> 访问本页；在路由器 WiFi 下则用页首显示的设备 IP 访问。扫描会短暂占用射频，LSR1-Hub 可能掉线；重连该热点或等系统自动恢复后，本页会继续取回扫描结果。<br>“关闭路由器 WiFi”会断开路由器并停止自动重连、WiFi UDP 自动暂停，但配置热点仍可用；再次点击“开启路由器 WiFi”会用已保存的密码重连。</p>
      <label class="ctl">
        <div class="row"><span class="name">WiFi 名称（SSID）</span></div>
        <input id="wifiSsid" type="text" maxlength="32" autocomplete="off" spellcheck="false" placeholder="扫描后点选，或手动输入 2.4G SSID">
      </label>
      <label class="ctl">
        <div class="row"><span class="name">WiFi 密码</span></div>
        <input id="wifiPass" type="password" maxlength="64" autocomplete="off" spellcheck="false" placeholder="留空表示开放网络">
      </label>
      <div class="wifi-actions">
        <button id="btnWifiScan" type="button">扫描附近 WiFi</button>
        <button id="btnWifiConnect" type="button" class="primary">保存并连接</button>
        <button id="btnWifiPower" type="button" class="ghost">关闭路由器 WiFi</button>
        <button id="btnWifiForget" type="button" class="ghost">忘记</button>
      </div>
      <div id="wifiScanMeta" class="mini">点击“扫描附近 WiFi”查看 2.4 GHz 网络，点列表项可填入 SSID。</div>
      <div id="wifiScanList" class="wifi-list"></div>
    </details>
    <details open>
      <summary>无线 TCode 输出 · WiFi UDP / 蓝牙 BLE</summary>
      <div class="badges">
        <span id="udpBadge" class="badge off">WiFi UDP 关闭</span>
        <span id="bleBadge" class="badge off">BLE 未就绪</span>
      </div>
      <div id="transportFields"></div>
      <p class="footnote">WiFi UDP 只在设备连接路由器后工作：目标 <code>auto</code> 自动使用路由器子网广播，也可填电脑在路由器下的具体 IP；默认端口 8889。BLE 广播名 <code>LSR1</code>，Nordic UART TX 通知 UUID 为 <code>6E400003-B5A3-F393-E0A9-E50E24DCCA9E</code>。PC 桥接工具见仓库 <code>tools/ble_bridge.py</code>。</p>
    </details>
    <div class="save-row">
      <button id="btnSave" class="primary big">保存并应用</button>
    </div>
    <p class="footnote">修改参数后点“保存并应用”。配置写入 ESP32 的 NVS，掉电保留。最小行程就是零点（L0=0），改它会平移零位；总行程只管从零位到 9999 的跨度，不改零位。</p>
  </section>
</main>

<footer>
  ESP32-S3 Web Hub · 配置热点 <code>LSR1-Hub</code> → <code>http://192.168.4.1</code>；连接路由器后可访问页首显示的设备 IP。<br>
  USB 串口（COM 口）仍照常输出 TCode；路由器 WiFi 下用 UDP，路由器无法加入时可用 BLE 桥接。网页调参不会中断串口。
</footer>
<div id="toast"></div>

<script>
"use strict";
const $ = s => document.querySelector(s);
const FIELDS = [
  {k:"minStrokeCm", group:"primary", type:"range", name:"最小行程（零点）", min:0, max:100, step:0.1, dec:1, unit:"cm",
   hint:"L0=0 对应的距离。调它，零位随之平移并保存；也可用“立即归零”取当前距离。"},
  {k:"strokeCm", group:"primary", type:"range", name:"总行程", min:0.5, max:30, step:0.1, dec:1, unit:"cm",
   hint:"从最小行程(L0=0)到最大行程(L0=9999)的完整距离跨度。默认 7.5 cm"},
  {k:"detectMaxCm", group:"primary", type:"range", name:"检测上限", min:3, max:100, step:0.1, dec:1, unit:"cm",
   hint:"物体超过这个距离就不算目标。默认 13 cm"},
  {k:"ema", group:"primary", type:"range", name:"距离平滑 EMA", min:0.05, max:1, step:0.01, dec:2, unit:"",
   hint:"越小越平滑但更慢；1 = 不平滑。默认 0.35"},
  {k:"autoZero", group:"primary", type:"switch", name:"首次自动取零", min:1, max:0,
   hint:"仅用于尚未设置最小行程时：稳定后自动取当前距离为最小行程（本次上电有效，点“保存并应用”或“立即归零”才写入 NVS）。之后不再自动覆盖，可用滑块改零位"},
  {k:"tofHz", group:"tof", type:"range", name:"ToF 侦测速率（4×4）", min:1, max:60, step:1, dec:0, unit:"Hz",
   hint:"分辨率固定 4×4。可选 1–60 Hz，默认 30 Hz；保存后立即重启测距生效，切换时会短暂丢几帧。"},
  {k:"detectMinCm", group:"adv", type:"range", name:"检测下限（太近忽略）", min:0.5, max:20, step:0.1, dec:1, unit:"cm", hint:"默认 3 cm；小于此距离的测量被忽略"},
  {k:"minZones", group:"adv", type:"range", name:"最少有效分区", min:1, max:8, step:1, dec:0, unit:"个", hint:"默认 2；越小越灵敏但更容易被单点噪声触发"},
  {k:"clusterMm", group:"adv", type:"range", name:"同簇深度差", min:10, max:200, step:1, dec:0, unit:"mm", hint:"距离差在此以内的有效分区才归为同一簇。默认 80 mm"},
  {k:"lostMs", group:"adv", type:"range", name:"目标丢失判定延迟", min:50, max:2000, step:10, dec:0, unit:"ms", hint:"连续无目标超过此时间才判定 BODY LOST 并保持 L0。默认 300 ms"},
  {k:"zeroStableMs", group:"adv", type:"range", name:"首次自动取零稳定时间", min:200, max:5000, step:50, dec:0, unit:"ms", hint:"尚未设置最小行程时，目标静止多久后自动取零。默认 1000 ms"},
  {k:"zeroJitterMm", group:"adv", type:"range", name:"首次自动取零抖动阈值", min:2, max:100, step:1, dec:0, unit:"mm", hint:"首次静止判定允许的最大距离抖动。默认 20 mm"},
  {k:"zeroMinCm", group:"adv", type:"range", name:"首次自动取零窗口下限", min:1, max:50, step:0.1, dec:1, unit:"cm", hint:"只有在此距离以上才允许首次自动取零。默认 4 cm"},
  {k:"zeroMaxCm", group:"adv", type:"range", name:"首次自动取零窗口上限", min:1, max:100, step:0.1, dec:1, unit:"cm", hint:"只有在此距离以下才允许首次自动取零。默认 13 cm"},
  {k:"udpEnabled", group:"transport", type:"switch", name:"WiFi UDP TCode 输出", min:1, max:0,
   hint:"设备连接路由器后，通过路由器 LAN 发送 UDP 帧（默认 auto:8889）。默认关闭；USB/蓝牙仍可同时输出"},
  {k:"udpHost", group:"transport", type:"text", name:"UDP 目标地址", hint:"auto = 自动使用路由器子网广播；也可填电脑在路由器 WiFi 下的 IP（例如 192.168.1.50）"},
  {k:"udpPort", group:"transport", type:"number", name:"UDP 目标端口", min:1, max:65535, step:1, dec:0, unit:"", hint:"BusDriver 的 UDP 输入端口；默认 8889"},
  {k:"bleEnabled", group:"transport", type:"switch", name:"蓝牙 BLE TCode 输出", min:1, max:0,
   hint:"广播名 LSR1；订阅 Nordic UART Service TX 通知即可收到 L0xxxx。默认为开"}
];
const STATE_TEXT = {
  TOF_FAIL:["TOF FAIL · 传感器未就绪","bad"],
  HOLD_STILL:["HOLD STILL · 等待取零","warn"],
  PAUSED:["PAUSED · 已暂停","muted"],
  OUT_OF_RANGE:["OUT OF RANGE · 超出范围 / 保持 L0","warn"],
  TRACKING:["TRACKING · 正在追踪","ok"]
};
const HIST_MAX = 300;
const hist = [];
let dirty = false, ready = false, last = null, wifiInitDone = false, wifiScanBusy = false;

function fmtValue(f, v){
  return Number(v).toFixed(f.dec) + (f.unit ? " " + f.unit : "");
}
function buildFields(){
  for (const f of FIELDS){
    const boxId = {adv:"#advFields", transport:"#transportFields", tof:"#tofFields"}[f.group] || "#primaryFields";
    const box = $(boxId);
    const el = document.createElement("label");
    if (f.type === "range" || f.type === "number" || f.type === "text"){
      el.className = "ctl";
      const inputType = f.type === "range" ? "range" : (f.type === "number" ? "number" : "text");
      let attrs = "";
      if (f.type === "range") attrs = ' min="' + f.min + '" max="' + f.max + '" step="' + f.step + '"';
      else if (f.type === "number") attrs = ' min="' + f.min + '" max="' + f.max + '" step="' + (f.step || 1) + '"';
      else attrs = ' inputmode="decimal" autocomplete="off" spellcheck="false"';
      const showsValue = f.type !== "text";
      const outHtml = showsValue ? '<output id="o_' + f.k + '">–</output>' : '';
      el.innerHTML =
        '<div class="row"><span class="name">' + f.name + '</span>' + outHtml + '</div>' +
        '<input id="i_' + f.k + '" type="' + inputType + '"' + attrs + '>' +
        '<small>' + f.hint + '</small>';
      box.appendChild(el);
      const inp = $("#i_" + f.k);
      inp.addEventListener("input", () => {
        if (showsValue) $("#o_" + f.k).textContent = fmtValue(f, inp.value);
        setDirty(true);
      });
    } else {
      el.className = "switch";
      el.innerHTML =
        '<span><span class="name">' + f.name + '</span><small>' + f.hint + '</small></span>' +
        '<input id="i_' + f.k + '" type="checkbox">';
      box.appendChild(el);
      $("#i_" + f.k).addEventListener("change", () => setDirty(true));
    }
  }
}
function fillForm(cfg){
  for (const f of FIELDS){
    const inp = $("#i_" + f.k);
    if (f.type === "switch"){
      inp.checked = !!cfg[f.k];
    } else if (f.type === "text"){
      inp.value = cfg[f.k] ?? "";
    } else {
      inp.value = cfg[f.k];
      $("#o_" + f.k).textContent = fmtValue(f, inp.value);
    }
  }
  setDirty(false);
}
function readForm(){
  const o = {};
  for (const f of FIELDS){
    const inp = $("#i_" + f.k);
    if (f.type === "switch") o[f.k] = inp.checked ? 1 : 0;
    else if (f.type === "text") o[f.k] = inp.value.trim();
    else o[f.k] = Number(inp.value);
  }
  return o;
}
function setDirty(v){
  dirty = v;
  const el = $("#dirty");
  el.textContent = v ? "● 有未保存修改" : "已同步";
  el.className = "mini" + (v ? " dirty" : "");
}
function toast(msg){
  const t = $("#toast");
  t.textContent = msg;
  t.classList.add("show");
  clearTimeout(toast._t);
  toast._t = setTimeout(() => t.classList.remove("show"), 2600);
}
function fmtAge(ms){
  if (!Number.isFinite(ms) || ms < 0) return "–";
  if (ms < 1000) return Math.round(ms) + " ms";
  return (ms / 1000).toFixed(1) + " s";
}
function setConnection(ok){
  const c = $("#conn");
  c.classList.toggle("on", ok);
  c.classList.toggle("err", !ok);
  $("#connText").textContent = ok ? "在线 · 200ms 刷新" : "连接中断，重试中…";
}
function handleStatus(j){
  last = j;
  const st = STATE_TEXT[j.state] || [j.state || "UNKNOWN", "muted"];
  const chip = $("#state");
  chip.textContent = st[0];
  chip.className = "chip " + st[1];
  document.body.dataset.state = j.state;

  if (j.target){
    $("#dist").textContent = Number(j.distance).toFixed(1);
    $("#distSub").textContent = "原始 " + Number(j.raw).toFixed(1) + " mm · 最小行程 " + (j.zero ? Number(j.zeroDist).toFixed(1) + " mm" : "未设置");
  } else if (j.tof){
    $("#dist").textContent = "--";
    $("#distSub").textContent = "当前距离无有效目标";
  } else {
    $("#dist").textContent = "--";
    $("#distSub").textContent = "ToF 未就绪";
  }
  $("#l0").textContent = String(j.l0).padStart(4, "0");
  $("#knob").style.left = (Math.max(0, Math.min(9999, j.l0)) / 9999 * 100).toFixed(2) + "%";
  $("#zones").textContent = (j.target ? j.zones : 0) + " / 16";
  $("#zero").textContent = j.zero ? Number(j.zeroDist).toFixed(1) : "未归零";
  $("#age").textContent = j.target ? fmtAge(j.targetAgeMs) : "—";
  $("#clients").textContent = j.clients;
  const cfgNow = j.cfg || {};
  const tofBadge = $("#tofBadge");
  const setHz = Number(cfgNow.tofHz || 0);
  if (!j.tof){
    tofBadge.textContent = "ToF 未就绪";
    tofBadge.className = "badge bad";
  } else {
    const measured = Number(j.tofMeasuredHz || 0);
    const measuredText = measured > 0 ? measured.toFixed(1) + " Hz" : "--";
    if (j.tofAppliedHz !== setHz){
      tofBadge.textContent = "4×4 · 设定 " + setHz + " Hz · 正在切换…";
      tofBadge.className = "badge warn";
    } else {
      tofBadge.textContent = "4×4 · 设定 " + setHz + " Hz · 实测 " + measuredText;
      tofBadge.className = "badge ok";
    }
  }
  const wifiBadge = $("#wifiBadge"), wifiRssi = $("#wifiRssi"), netHint = $("#netHint");
  if (j.staState === "connected"){
    wifiBadge.textContent = "路由器已连 · " + j.staSsid;
    wifiBadge.className = "badge ok";
    wifiRssi.textContent = "信号 " + j.staRssi + " dBm · IP " + j.staIp;
    wifiRssi.className = "badge ok";
    netHint.textContent = "配置热点 192.168.4.1  /  路由器 http://" + j.staIp + "/";
  } else if (j.staState === "connecting"){
    wifiBadge.textContent = "连接 " + j.staSsid + " 中…";
    wifiBadge.className = "badge warn";
    wifiRssi.textContent = "等待路由器分配 IP";
    wifiRssi.className = "badge warn";
    netHint.textContent = "正在连接路由器 " + j.staSsid + "… · 配置热点 192.168.4.1";
  } else if (j.staState === "failed"){
    wifiBadge.textContent = "路由器连接失败 · " + j.staSsid;
    wifiBadge.className = "badge bad";
    wifiRssi.textContent = "检查 2.4G / SSID / 密码，稍后自动重试";
    wifiRssi.className = "badge off";
    netHint.textContent = "路由器连接失败 · 配置热点 192.168.4.1";
  } else if (j.staState === "disabled"){
    wifiBadge.textContent = "路由器 WiFi 模式已关闭";
    wifiBadge.className = "badge off";
    wifiRssi.textContent = "仍可用 LSR1-Hub 配置热点";
    wifiRssi.className = "badge off";
    netHint.textContent = "路由器 WiFi 已关闭 · 配置热点 192.168.4.1";
  } else {
    wifiBadge.textContent = "路由器：未配置";
    wifiBadge.className = "badge off";
    wifiRssi.textContent = "配置热点 192.168.4.1";
    wifiRssi.className = "badge off";
    netHint.textContent = "配置热点 LSR1-Hub · 192.168.4.1";
  }
  $("#btnWifiPower").textContent = j.staEnabled ? "关闭路由器 WiFi" : "开启路由器 WiFi";
  const udpBadge = $("#udpBadge"), bleBadge = $("#bleBadge");
  if (!cfgNow.udpEnabled){
    udpBadge.textContent = "WiFi UDP 关闭";
    udpBadge.className = "badge off";
  } else if (j.staState === "disabled"){
    udpBadge.textContent = "UDP 已暂停 · 路由器 WiFi 关闭";
    udpBadge.className = "badge off";
  } else if (j.staState !== "connected"){
    udpBadge.textContent = "UDP 等待路由器连接…";
    udpBadge.className = "badge warn";
  } else if (j.udpBound){
    udpBadge.textContent = "WiFi UDP 已发 " + Number(j.udpPackets || 0) + " 包" + (j.udpErrors ? " · 错 " + j.udpErrors : "");
    udpBadge.className = "badge ok";
  } else {
    udpBadge.textContent = "WiFi UDP 绑定中…";
    udpBadge.className = "badge warn";
  }
  if (!cfgNow.bleEnabled){
    bleBadge.textContent = "BLE 关闭";
    bleBadge.className = "badge off";
  } else if (j.bleConnected){
    bleBadge.textContent = "BLE 已连接 · 通知 " + Number(j.bleNotifications || 0) + " 条";
    bleBadge.className = "badge ok";
  } else if (j.bleAdvertising){
    bleBadge.textContent = "BLE 广播中 · 等待连接";
    bleBadge.className = "badge warn";
  } else {
    bleBadge.textContent = "BLE 未就绪";
    bleBadge.className = "badge off";
  }

  hist.push({
    d: j.target ? j.distance : null,
    raw: j.target ? j.raw : null,
    l0: j.l0,
    zero: j.zero ? j.zeroDist : null
  });
  while (hist.length > HIST_MAX) hist.shift();
  drawCharts();

  if (!wifiInitDone){
    $("#wifiSsid").value = j.staSsid || "";
    wifiInitDone = true;
  }
  if (!ready && j.cfg){ ready = true; fillForm(j.cfg); }
  else if (!dirty && j.cfg) fillForm(j.cfg);
}
function prepCanvas(cv){
  const dpr = window.devicePixelRatio || 1;
  const r = cv.getBoundingClientRect();
  const w = Math.max(200, Math.round(r.width * dpr));
  const h = Math.round(r.height * dpr);
  if (cv.width !== w || cv.height !== h){ cv.width = w; cv.height = h; }
  const ctx = cv.getContext("2d");
  ctx.setTransform(dpr, 0, 0, dpr, 0, 0);
  return {ctx, w: r.width, h: r.height};
}
function plot(cv, title, series, min, max, fixedRange){
  const p = prepCanvas(cv), ctx = p.ctx, w = p.w, h = p.h;
  const pad = {l: 45, r: 11, t: 12, b: 21};
  const gw = w - pad.l - pad.r, gh = h - pad.t - pad.b;
  ctx.clearRect(0, 0, w, h);
  ctx.font = "10px Consolas, monospace";
  ctx.fillStyle = "#69839d";
  ctx.strokeStyle = "rgba(120,155,190,.14)";
  ctx.lineWidth = 1;
  const y = v => pad.t + gh - (v - min) / (max - min) * gh;
  for (let i = 0; i <= 4; i++){
    const v = min + (max - min) * i / 4;
    const yy = y(v);
    ctx.beginPath(); ctx.moveTo(pad.l, yy); ctx.lineTo(w - pad.r, yy); ctx.stroke();
    ctx.fillText(fixedRange ? String(Math.round(v)) : v.toFixed(0), 4, yy + 3);
  }
  // vertical time grid: each vertical line = 120 samples (~24 s)
  ctx.strokeStyle = "rgba(120,155,190,.08)";
  for (let i = 1; i < 4; i++){
    const xx = pad.l + gw * i / 4;
    ctx.beginPath(); ctx.moveTo(xx, pad.t); ctx.lineTo(xx, pad.t + gh); ctx.stroke();
  }
  const n = hist.length;
  const xAt = i => pad.l + (n <= 1 ? gw : gw * i / Math.max(1, HIST_MAX - 1));
  // if fewer than HIST_MAX samples, right-align history
  const xOff = pad.l + gw * Math.max(0, (HIST_MAX - n) / Math.max(1, HIST_MAX - 1));
  const X = i => pad.l + gw * (HIST_MAX - Math.max(n - i, 0) - 0) / (HIST_MAX - 1);
  // simpler: plot samples at increasing positions ending at right edge
  const xp = i => n <= 1 ? w - pad.r : pad.l + gw - (n - 1 - i) * gw / (HIST_MAX - 1);
  function drawLine(key, color, width){
    ctx.beginPath(); ctx.strokeStyle = color; ctx.lineWidth = width;
    let started = false;
    for (let i = 0; i < n; i++){
      const v = hist[i][key];
      if (v === null || v === undefined){ started = false; continue; }
      const xx = xp(i), yy = y(Math.max(min, Math.min(max, v)));
      if (!started){ ctx.moveTo(xx, yy); started = true; } else ctx.lineTo(xx, yy);
    }
    ctx.stroke();
  }
  if (series.zero){
    let z = null;
    for (let i = n - 1; i >= 0; i--) if (hist[i].zero !== null){ z = hist[i].zero; break; }
    if (z !== null && z >= min && z <= max){
      ctx.save(); ctx.setLineDash([4, 4]); ctx.strokeStyle = "rgba(255,180,84,.72)"; ctx.lineWidth = 1;
      ctx.beginPath(); ctx.moveTo(pad.l, y(z)); ctx.lineTo(w - pad.r, y(z)); ctx.stroke(); ctx.restore();
    }
  }
  if (series.raw) drawLine("raw", "rgba(150,180,205,.28)", 1.2);
  drawLine(series.key, series.color, 2.1);
  if (n === 0){
    ctx.fillStyle = "#69839d"; ctx.font = "12px 'Microsoft YaHei',sans-serif";
    ctx.fillText("等待数据…", pad.l + 12, pad.t + 24);
  }
}
function drawCharts(){
  let lo = 0, hi = 200;
  const vals = [];
  for (const h of hist){
    if (h.d !== null) vals.push(h.d);
    if (h.raw !== null) vals.push(h.raw);
    if (h.zero !== null) vals.push(h.zero);
  }
  if (vals.length){
    lo = Math.floor(Math.min(...vals) / 10) * 10 - 10;
    hi = Math.ceil(Math.max(...vals) / 10) * 10 + 10;
    if (hi - lo < 40) { hi += 20; lo -= 20; }
    lo = Math.max(0, lo);
  }
  plot($("#chartDist"), "距离历史", {key:"d", raw:true, zero:true, color:"#39d9c2"}, lo, hi, false);
  plot($("#chartL0"), "L0 历史", {key:"l0", color:"#ffb454"}, 0, 9999, true);
}
async function fetchStatus(){
  const r = await fetch("/api/status", {cache:"no-store"});
  if (!r.ok) throw new Error("HTTP " + r.status);
  const j = await r.json();
  if (!j.ok) throw new Error(j.error || "bad status");
  handleStatus(j);
}
async function poll(){
  try { await fetchStatus(); setConnection(true); }
  catch (e){ setConnection(false); }
  setTimeout(poll, 200);
}
async function postAction(what){
  try {
    const r = await fetch("/api/action?do=" + encodeURIComponent(what), {method:"POST"});
    const j = await r.json();
    if (!j.ok) throw new Error(j.error || "failed");
    toast(j.msg || "已执行");
    await fetchStatus(); setConnection(true);
  } catch(e){ toast("操作失败：" + e.message); }
}
$("#btnZero").addEventListener("click", () => postAction("zero"));
$("#btnPause").addEventListener("click", () => postAction("toggle"));
$("#btnDefaults").addEventListener("click", async () => {
  if (!confirm("把所有可调参数恢复为默认值？")) return;
  try {
    const r = await fetch("/api/action?do=defaults", {method:"POST"});
    const j = await r.json();
    if (!j.ok) throw new Error(j.error || "failed");
    ready = false; setDirty(false); await fetchStatus(); toast("已恢复默认参数");
  } catch(e){ toast("恢复默认失败：" + e.message); }
});
$("#btnSave").addEventListener("click", async () => {
  const body = new URLSearchParams(readForm());
  try {
    const r = await fetch("/api/config", {
      method:"POST", headers:{"Content-Type":"application/x-www-form-urlencoded"}, body
    });
    const j = await r.json();
    if (!j.ok) throw new Error(j.error || "failed");
    setDirty(false);
    ready = false;
    await fetchStatus(); setConnection(true);
    toast("已保存并应用");
  } catch(e){ toast("保存失败：" + e.message); }
});
function renderWifiNetworks(networks){
  const list = $("#wifiScanList");
  list.replaceChildren();
  const bySsid = new Map();
  for (const n of networks || []){
    if (!n.ssid) continue;
    const old = bySsid.get(n.ssid);
    if (!old || n.rssi > old.rssi) bySsid.set(n.ssid, n);
  }
  const items = Array.from(bySsid.values()).sort((a, b) => b.rssi - a.rssi);
  if (!items.length){
    $("#wifiScanMeta").textContent = "没有发现 2.4 GHz 网络；可手动输入 SSID。";
    return;
  }
  $("#wifiScanMeta").textContent = "找到 " + items.length + " 个 2.4 GHz 网络；点一项填入 SSID。";
  for (const n of items){
    const b = document.createElement("button");
    b.type = "button";
    b.className = "wifi-item";
    const name = document.createElement("span");
    name.className = "ssid";
    name.textContent = n.ssid;
    const meta = document.createElement("span");
    meta.className = "meta";
    meta.textContent = n.rssi + " dBm · 信道 " + n.ch + " · " + (n.enc ? "加密" : "开放");
    b.append(name, meta);
    b.addEventListener("click", () => {
      $("#wifiSsid").value = n.ssid;
      $("#wifiPass").focus();
    });
    list.appendChild(b);
  }
}
async function startWifiScan(){
  if (wifiScanBusy) return;
  wifiScanBusy = true;
  const btn = $("#btnWifiScan");
  btn.disabled = true;
  $("#wifiScanMeta").textContent = "正在扫描 2.4 GHz 网络…（扫描时热点可能短暂掉线）";
  try {
    let j = null;
    for (let i = 0; i < 140; i++){
      if (i > 0) await new Promise(resolve => setTimeout(resolve, 500));
      let r = null;
      try {
        r = await fetch(i === 0 ? "/api/wifi/scan?start=1" : "/api/wifi/scan", {cache:"no-store"});
      } catch(networkError) {
        // Scanning can make the LSR1-Hub AP temporarily unavailable.
        // Keep the page alive and resume when the user reconnects / Windows renews it.
        j = null;
      }
      if (r){
        j = await r.json();
        if (!j.ok) throw new Error(j.error || ("HTTP " + r.status));
      }
      if (!j){
        $("#wifiScanMeta").textContent = "扫描进行中… LSR1-Hub 可能短暂掉线，请重新连接该热点；本页会自动继续取回扫描结果。";
        continue;
      }
      if (j.failed) throw new Error("扫描失败，请重试");
      if (!j.scanning){
        renderWifiNetworks(j.networks || []);
        return;
      }
      $("#wifiScanMeta").textContent = "正在扫描 2.4 GHz 网络…（热点可能短暂掉线，页面会自动继续）";
    }
    throw new Error("扫描超时");
  } catch(e){
    $("#wifiScanMeta").textContent = "扫描失败：" + e.message;
    toast("扫描失败：" + e.message);
  } finally {
    wifiScanBusy = false;
    btn.disabled = false;
  }
}
async function connectWifi(){
  const ssid = $("#wifiSsid").value.trim();
  const pass = $("#wifiPass").value;
  if (!ssid){ toast("请先扫描并选择 WiFi，或手动输入 SSID"); return; }
  const btn = $("#btnWifiConnect");
  btn.disabled = true;
  try {
    const body = new URLSearchParams({ssid, password: pass});
    const r = await fetch("/api/wifi/connect", {
      method:"POST", headers:{"Content-Type":"application/x-www-form-urlencoded"}, body
    });
    const j = await r.json();
    if (!j.ok) throw new Error(j.error || ("HTTP " + r.status));
    toast(j.msg || "正在连接路由器 WiFi");
    $("#wifiPass").value = "";
    setTimeout(fetchStatus, 500);
  } catch(e){ toast("连接设置失败：" + e.message); }
  finally { btn.disabled = false; }
}
async function forgetWifi(){
  if (!confirm("忘记已保存的路由器 WiFi？设备仍会保留 LSR1-Hub 配置热点。")) return;
  const btn = $("#btnWifiForget");
  btn.disabled = true;
  try {
    const r = await fetch("/api/wifi/forget", {method:"POST"});
    const j = await r.json();
    if (!j.ok) throw new Error(j.error || ("HTTP " + r.status));
    toast(j.msg || "已忘记路由器 WiFi");
    $("#wifiPass").value = "";
    setTimeout(fetchStatus, 300);
  } catch(e){ toast("忘记失败：" + e.message); }
  finally { btn.disabled = false; }
}
async function setWifiPower(enable){
  const btn = $("#btnWifiPower");
  btn.disabled = true;
  try {
    const body = new URLSearchParams({enabled: enable ? "1" : "0"});
    const r = await fetch("/api/wifi/power", {
      method:"POST", headers:{"Content-Type":"application/x-www-form-urlencoded"}, body
    });
    const j = await r.json();
    if (!j.ok) throw new Error(j.error || ("HTTP " + r.status));
    toast(j.msg || (enable ? "已开启路由器 WiFi" : "已关闭路由器 WiFi"));
    setTimeout(fetchStatus, 400);
  } catch(e){ toast("切换路由器 WiFi 失败：" + e.message); }
  finally { btn.disabled = false; }
}
$("#btnWifiScan").addEventListener("click", startWifiScan);
$("#btnWifiConnect").addEventListener("click", connectWifi);
$("#btnWifiPower").addEventListener("click", () => {
  const enable = last ? !last.staEnabled : false;
  if (!enable && !confirm("关闭路由器 WiFi 模式？设备会断开路由器；仍可用 LSR1-Hub 配置热点访问 Web Hub。")) return;
  setWifiPower(enable);
});
$("#btnWifiForget").addEventListener("click", forgetWifi);
window.addEventListener("resize", () => drawCharts());
buildFields();
poll();
</script>
</body>
</html>

)LSR1HTML";
