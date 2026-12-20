// The shared parts of the web page of the firmwares: the head with the styles, the header, the Wi-Fi tab, the Maintenance card and the common script. A product gives
// its title, its tabs, its sections, its Device card and its script (PageParts); pageChunks() puts them in order. Same layout and style as the page of esp-musicvisualizer.
#include "web_page.h"

namespace kit {

namespace {
const char kHead1[] PROGMEM = R"HTML(<!doctype html>
<html lang="en"><head><meta charset="utf-8"><meta name="viewport" content="width=device-width,initial-scale=1">
<title>)HTML";
const char kHead2[] PROGMEM = R"HTML(</title>
<style>
:root{color-scheme:light dark;--bg:#f4f5f7;--card:#fff;--fg:#1c1e22;--mut:#6a7079;--acc:#2d6cdf;--bd:#d9dce1;--ok:#1a9a5b;--bad:#d2402f}
@media(prefers-color-scheme:dark){:root{--bg:#14161a;--card:#1d2026;--fg:#e6e8ec;--mut:#98a0ab;--acc:#6b9bff;--bd:#2f343c;--ok:#3ccf88;--bad:#ff6b5a}}
*{box-sizing:border-box}body{margin:0;background:var(--bg);color:var(--fg);font:15px/1.45 system-ui,sans-serif}
header{padding:14px 16px;display:flex;align-items:center;gap:10px;flex-wrap:wrap}header h1{font-size:18px;margin:0;flex:1}
nav{display:flex;gap:4px;padding:0 12px;overflow-x:auto}nav button{border:0;background:none;color:var(--mut);padding:10px 12px;font:inherit;border-bottom:2px solid transparent;cursor:pointer}
nav button.on{color:var(--fg);border-color:var(--acc)}
main{max-width:720px;margin:0 auto;padding:12px 16px 40px}section{display:none}section.on{display:block}
.card{background:var(--card);border:1px solid var(--bd);border-radius:10px;padding:14px 16px;margin:12px 0}
.card h2{font-size:14px;margin:0 0 10px;color:var(--mut);text-transform:uppercase;letter-spacing:.05em}
.row{display:flex;align-items:center;gap:10px;margin:8px 0;flex-wrap:wrap}.row>label{flex:0 0 150px;color:var(--mut)}
.row input[type=text],.row input[type=password],.row input[type=number],.row select{flex:1;min-width:120px;padding:7px 9px;border:1px solid var(--bd);border-radius:6px;background:var(--bg);color:var(--fg);font:inherit}
.row input[type=range]{flex:1;min-width:120px}.row output{min-width:40px;text-align:right;color:var(--mut)}
button.b{background:var(--acc);color:#fff;border:0;border-radius:6px;padding:8px 14px;font:inherit;cursor:pointer}button.b.alt{background:none;color:var(--acc);border:1px solid var(--acc)}button.b.bad{background:var(--bad)}
.k{display:flex;justify-content:space-between;padding:4px 0;border-bottom:1px solid var(--bd)}.k:last-child{border:0}.k span:first-child{color:var(--mut)}.k span:last-child{text-align:right;word-break:break-all}
.dot{display:inline-block;width:9px;height:9px;border-radius:50%;background:var(--mut);margin-right:6px}.dot.ok{background:var(--ok)}
.net{display:flex;justify-content:space-between;padding:9px 4px;border-bottom:1px solid var(--bd);cursor:pointer}.net:hover{background:var(--bg)}
.msg{margin:8px 0;color:var(--mut)}.msg.err{color:var(--bad)}.msg.ok{color:var(--ok)}small{color:var(--mut)}
</style></head><body>
<header><h1 id="title">)HTML";
const char kHead3[] PROGMEM = R"HTML(</h1><span id="conn"><span class="dot" id="dot"></span><span id="connText">…</span></span></header>
<nav id="nav">)HTML";
const char kNav[] PROGMEM = R"HTML(<button data-t="wifi">Wi-Fi</button><button data-t="system">System</button></nav>
<main>
)HTML";
const char kWifiSection[] PROGMEM = R"HTML(<section id="wifi">
 <div class="card"><h2>Network</h2><div id="wnow" class="msg"></div>
  <div class="row"><button class="b alt" id="scan">Scan for networks</button></div><div id="nets"></div>
  <div class="row"><label for="ssid">Network name</label><input id="ssid" type="text" maxlength="32" autocapitalize="off" autocomplete="off"></div>
  <div class="row"><label for="pass">Password</label><input id="pass" type="password" maxlength="63" autocomplete="off"></div>
  <div class="row"><label></label><button class="b" id="wsave">Save and restart</button></div>
  <div class="msg" id="wmsg"></div>
  <small>After the restart the device joins this network; find it at its address or at <b id="hostline"></b>. If it cannot join, it opens its own network again.</small></div>
</section>
<section id="system">
)HTML";
const char kPairingCard[] PROGMEM = R"HTML( <div class="card" id="pairCard"><h2>Pairing</h2>
  <div class="row"><label for="ptoken">Token</label><input id="ptoken" type="text" readonly></div>
  <div class="row"><label></label><button class="b alt" id="pcopy">Copy</button><button class="b alt" id="pnew">New token</button></div>
  <div id="precs"></div>
  <div id="pcode" style="display:none">
   <div class="row"><label for="pcodev">Pairing code</label><input id="pcodev" type="text" readonly><button class="b alt" id="pcnew">New code</button></div>
   <div class="row"><label>Pairing window</label><span id="pwin"></span></div>
  </div>
  <div class="msg" id="pmsg"></div>
  <small>A server that pairs with this device proves who it is, and nobody else can play to it (switch off the unpaired access to require this). Enter the token at the server to pair.
  The token is a secret: whoever has it can pair a server with this device. A new token does not unpair the servers that are paired.
  <span id="pcodehelp" style="display:none"><br>To pair with the code instead, hold the BOOT button for two seconds (the window is open for five minutes; hold again to close it), choose the static code at the server and type the code
  above. Anyone who sees the code can pair while the window is open: keep it to yourself, and do not open the window when you do not pair.</span></small></div>
)HTML";
const char kMaintenance[] PROGMEM = R"HTML( <div class="card"><h2>Maintenance</h2>
  <div class="row"><button class="b alt" id="reboot">Restart</button><button class="b bad" id="reset">Factory reset</button></div>
  <div class="row"><label for="fw">Firmware</label><input id="fw" type="file" accept=".bin"><button class="b alt" id="upd">Update</button></div>
  <div class="msg" id="mmsg"></div>
  <small>A factory reset erases the settings and the Wi-Fi network. Holding the BOOT button for 10 seconds does the same.</small></div>
</section>
</main>
<script>
const $=id=>document.getElementById(id);
async function api(path,opt){const r=await fetch(path,opt);if(r.status===401){location.reload();throw new Error('auth')}return r}
async function jget(p){return (await api(p)).json()}
async function jpost(p,b){const r=await api(p,{method:'POST',headers:{'Content-Type':'application/json'},body:JSON.stringify(b||{})});return {ok:r.ok,data:await r.json().catch(()=>({}))}}
function show(t){document.querySelectorAll('nav button').forEach(b=>b.classList.toggle('on',b.dataset.t===t));document.querySelectorAll('section').forEach(s=>s.classList.toggle('on',s.id===t));if(t==='wifi')scan()}
$('nav').onclick=e=>{if(e.target.dataset.t)show(e.target.dataset.t)};
function msg(id,t,c){const e=$(id);e.textContent=t;e.className='msg '+(c||'')}
$('reboot').onclick=async()=>{if(confirm('Restart the device?')){await jpost('/api/reboot');msg('mmsg','Restarting…','ok');setTimeout(()=>location.reload(),6000)}};
$('reset').onclick=async()=>{if(confirm('Erase all settings and the Wi-Fi network?')){await jpost('/api/reset');msg('mmsg','Erased. The device restarts and opens its own network.','ok')}};
$('upd').onclick=async()=>{const f=$('fw').files[0];if(!f){msg('mmsg','Choose a .bin file','err');return}const fd=new FormData();fd.append('firmware',f);msg('mmsg','Uploading…');try{const r=await api('/api/update',{method:'POST',body:fd});msg('mmsg',r.ok?'Updated. Restarting…':'The update failed',r.ok?'ok':'err');if(r.ok)setTimeout(()=>location.reload(),8000)}catch(e){msg('mmsg','The update failed','err')}};
async function scan(){$('nets').innerHTML='<div class="msg">Scanning…</div>';for(let i=0;i<12;i++){const r=await jget('/api/wifi/scan');if(!r.scanning){$('nets').innerHTML='';(r.networks||[]).sort((a,b)=>b.rssi-a.rssi).forEach(n=>{const d=document.createElement('div');d.className='net';d.innerHTML='<span></span><small></small>';d.firstChild.textContent=n.ssid||'(hidden)';d.lastChild.textContent=(n.secured?'🔒 ':'')+n.rssi+' dBm';d.onclick=()=>{$('ssid').value=n.ssid;$('pass').focus()};$('nets').appendChild(d)});if(!(r.networks||[]).length)$('nets').innerHTML='<div class="msg">No networks found.</div>';return}await new Promise(r=>setTimeout(r,1500))}$('nets').innerHTML='<div class="msg err">The scan did not finish.</div>'}
$('scan').onclick=scan;
$('wsave').onclick=async()=>{const ssid=$('ssid').value;if(!ssid){msg('wmsg','Enter the network name','err');return}const r=await jpost('/api/wifi',{ssid,password:$('pass').value});msg('wmsg',r.ok?'Saved. The device restarts and joins the network.':(r.data.error||'Not saved'),r.ok?'ok':'err')};
function kv(id,rows){$(id).innerHTML='';rows.forEach(([k,v])=>{const d=document.createElement('div');d.className='k';d.innerHTML='<span></span><span></span>';d.children[0].textContent=k;d.children[1].textContent=v;$(id).appendChild(d)})}
)HTML";
const char kPairingScript[] PROGMEM = R"HTML(
async function loadPairing(){const r=await jget('/api/pairing');$('ptoken').value=r.token||'';const box=$('precs');box.innerHTML='';(r.records||[]).forEach(x=>{const d=document.createElement('div');d.className='k';d.innerHTML='<span></span><button class="b alt"></button>';d.children[0].textContent=(x.name||'Server')+' ('+x.id.slice(0,8)+')';d.children[1].textContent='Unpair';d.children[1].onclick=async()=>{if(confirm('Remove this pairing?')){await jpost('/api/pairing/remove',{id:x.id});loadPairing()}};box.appendChild(d)});if(!(r.records||[]).length)box.innerHTML='<div class="msg">Not paired with any server.</div>';$('pcode').style.display=$('pcodehelp').style.display=r.codeAvailable?'':'none';$('pcodev').value=r.code||'';$('pwin').textContent=r.window==='open'?'open, '+Math.ceil(r.windowLeft/60)+' min left':r.window==='exhausted'?'open, but used up (five wrong codes): hold BOOT for 2 s to start a new one':'closed (hold the BOOT button for 2 s to open it)'}
$('pcopy').onclick=async()=>{try{await navigator.clipboard.writeText($('ptoken').value);msg('pmsg','Copied','ok')}catch(e){$('ptoken').select();msg('pmsg','Select the text and copy it','')}};
$('pnew').onclick=async()=>{if(confirm('Make a new token? The old one stops working.')){await jpost('/api/pairing/regenerate');loadPairing()}};
$('pcnew').onclick=async()=>{if(confirm('Make a new pairing code? The old one stops working.')){await jpost('/api/pairing/newcode');loadPairing()}};
loadPairing();setInterval(()=>{if(document.getElementById('system').classList.contains('on'))loadPairing()},3000);
)HTML";
const char kEnd[] PROGMEM = R"HTML(</script></body></html>)HTML";
}  // namespace

std::vector<Chunk> pageChunks(const PageParts& parts) {
    auto c = [](const char* s) { return Chunk{s, strlen(s)}; };
    std::vector<Chunk> out;
    out.reserve(16);
    out.push_back(c(kHead1));
    out.push_back(c(parts.title));
    out.push_back(c(kHead2));
    out.push_back(c(parts.title));
    out.push_back(c(kHead3));
    out.push_back(c(parts.nav));
    out.push_back(c(kNav));
    out.push_back(c(parts.sections));
    out.push_back(c(kWifiSection));
    out.push_back(c(parts.deviceCard));
    if (parts.pairing) out.push_back(c(kPairingCard));
    out.push_back(c(kMaintenance));
    if (parts.pairing) out.push_back(c(kPairingScript));
    out.push_back(c(parts.script));
    out.push_back(c(kEnd));
    return out;
}

size_t pageSize(const std::vector<Chunk>& chunks) {
    size_t n = 0;
    for (const Chunk& c : chunks) n += c.size;
    return n;
}

std::string assemblePage(const PageParts& parts) {
    std::string page;
    std::vector<Chunk> chunks = pageChunks(parts);
    page.reserve(pageSize(chunks));
    for (const Chunk& c : chunks) page.append(c.data, c.size);
    return page;
}

}  // namespace kit
