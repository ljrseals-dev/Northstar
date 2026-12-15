const views = {
  overview: {label:"Overview",title:"A clearer space to create.",description:"A desktop experience designed above the Darwin foundation."},
  applications: {label:"Applications",title:"Applications",description:"Installed and planned applications."},
  development: {label:"Development",title:"Build, explore, and research.",description:"Development tools and a terminal interface concept."},
  media: {label:"Media Studio",title:"Make room for creative work.",description:"Audio, video, and creative tools."},
  games: {label:"Games",title:"Play and explore.",description:"Interactive experiences and compatibility research."},
  system: {label:"System Monitor",title:"System visibility, when connected.",description:"Platform and resource status — simulated until a native provider exists."},
  security: {label:"Security",title:"Trust before action.",description:"Update integrity, protection, and recovery interfaces."},
  assistant: {label:"5-Senses AI",title:"A local-first cognitive workspace.",description:"Optional assistant integration; no model or microphone is accessed by this preview."}
};
const content = document.querySelector("#view-content");
const title = document.querySelector("#view-title");
const description = document.querySelector("#view-description");
const currentLabel = document.querySelector("#current-label");
const control = document.querySelector("#control-center");
const controlToggle = document.querySelector("#control-toggle");
const about = document.querySelector("#about-dialog");
let activeView = "overview";
let paused = false;

function panel(inner, extra="") {
  return '<section class="content-panel '+extra+'">'+inner+'</section>';
}
function overview() {
  return '<div class="overview-grid"><article class="hero-panel"><div class="hero-copy"><span class="eyebrow">YOUR DESKTOP</span><h2>One workspace.<br>Many disciplines.</h2><p>Keep research, creative work, system tools, and local intelligence within reach.</p><button class="primary-button" data-view="applications">Explore applications →</button></div><div class="hero-emblem"><div class="emblem-ring"><span>N</span></div><small>NORTHSTAR DESKTOP</small></div></article><div class="stat-grid"><article class="metric-card"><span class="metric-icon">⌘</span><span class="eyebrow">SYSTEM BASE</span><strong>PureDarwin</strong><small>Target only · not detected</small></article><article class="metric-card"><span class="metric-icon">⬡</span><span class="eyebrow">SECURITY</span><strong>Trust model</strong><small>Native provider pending</small></article><article class="metric-card"><span class="metric-icon">✧</span><span class="eyebrow">COGNITIVE LAYER</span><strong>5-Senses</strong><small>Optional integration</small></article><article class="metric-card"><span class="metric-icon">◉</span><span class="eyebrow">SYSTEM STATUS</span><strong>Simulation</strong><small>No host telemetry</small></article></div><article class="wide-panel"><div class="panel-heading"><div><span class="eyebrow">QUICK LAUNCH</span><h3>Explore your workspace</h3></div><span class="tag">Preview modules</span></div><div class="quick-launch">'+["applications","development","media","games","system"].map(id=>'<button class="launch-item" data-view="'+id+'"><span class="metric-icon">'+({applications:"▦",development:"⌘",media:"♫",games:"◇",system:"◉"}[id])+'</span><strong>'+views[id].label+'</strong><small>'+views[id].description+'</small></button>').join("")+'</div></article></div>';
}
function applications() {
  const apps=[["Development","Terminal, build tools, and research workspace","Preview"],["Media Studio","Audio and creative production tools","Planned"],["Games","Game library and compatibility records","Planned"],["System Monitor","Read-only system health provider","Unavailable"],["5-Senses AI","Optional local cognitive service","Optional"]];
  return panel('<div class="panel-heading"><div><span class="eyebrow">APPLICATION CATALOG</span><h2>Workspace applications</h2><p>Catalog entries are descriptive only; installation and launch are not connected.</p></div><span class="tag">No package actions</span></div><div class="app-list">'+apps.map((a,i)=>'<div class="app-row"><span class="app-icon">'+["⌘","♫","◇","◉","✧"][i]+'</span><span><strong>'+a[0]+'</strong><small>'+a[1]+'</small></span><span class="app-arrow">'+a[2]+'</span></div>').join("")+'</div><div class="notice">No install, update, uninstall, or launch operation is available in this browser preview.</div>');
}
function development() {
  return panel('<div class="panel-heading"><div><span class="eyebrow">DEVELOPMENT WORKSPACE</span><h2>Terminal concept</h2><p>Illustrative output only — no shell process is started.</p></div><span class="tag">Non-executing</span></div><div class="terminal-card"><p><b>northstar@darwin</b> ~ % system-profile</p><p class="terminal-output">Platform target: PureDarwin / Darwin 25.5<br>Desktop layer: NORTHSTAR Desktop<br>Runtime state: simulated — no host calls<br>Next: validate display server, graphics, audio, and package interfaces</p><p><b>northstar@darwin</b> ~ % <span>_</span></p></div><div class="notice">The terminal is a visual mockup. It does not accept commands or access a host shell.</div>');
}
function media() {
  return panel('<span class="eyebrow">MEDIA STUDIO</span><h2>Creative tool interfaces</h2><div class="feature-grid"><article><strong>Audio production</strong><small>DAW and plugin compatibility research. No audio device access.</small></article><article><strong>Video workspace</strong><small>Editing and rendering application catalog. No media processing.</small></article><article><strong>Asset library</strong><small>Local project organization concept. No filesystem access.</small></article><article><strong>Signal tools</strong><small>DSP and measurement utilities. No device or signal access.</small></article></div><div class="notice">Application availability and hardware compatibility require separate PureDarwin validation.</div>');
}
function games() {
  return panel('<span class="eyebrow">GAMES</span><h2>Interactive experiences</h2><div class="feature-grid"><article><strong>Library</strong><small>Catalog and launch integration not connected.</small></article><article><strong>Compatibility</strong><small>Per-title graphics, runtime, input, and architecture checks required.</small></article><article><strong>Controllers</strong><small>Input provider unavailable.</small></article><article><strong>Performance</strong><small>Metrics are not collected by this preview.</small></article></div><div class="notice">A compatibility label must be backed by reproducible tests on the claimed architecture.</div>');
}
function system() {
  return panel('<div class="panel-heading"><div><span class="eyebrow">SYSTEM MONITOR</span><h2>Platform status</h2><p>All values below describe the target, not the device running this page.</p></div><span class="tag">Provider unavailable</span></div><div class="system-grid"><div class="system-tile"><span>Kernel family</span><strong>Darwin / XNU</strong><small>Target baseline: Darwin 25.5</small></div><div class="system-tile"><span>Display session</span><strong>Wayland target</strong><small>Argon/compositor integration pending</small></div><div class="system-tile"><span>Hardware metrics</span><strong>Unavailable</strong><small>No host resource query is made</small></div><div class="system-tile"><span>Build state</span><strong>Design preview</strong><small>No bootable image is produced here</small></div></div><div class="notice">A native status provider must be read-only, explicitly permissioned, and report unavailable rather than fabricate data.</div>');
}
function security() {
  return panel('<span class="eyebrow">SECURITY AND RECOVERY</span><h2>Trust before action</h2><div class="feature-grid"><article><strong>Signed metadata</strong><small>TUF-style trust and freshness verification is a design requirement; no verifier is connected.</small></article><article><strong>A/B update slots</strong><small>Inactive-slot staging and independent verification are not implemented.</small></article><article><strong>Boot probation</strong><small>Bounded boot attempts and boot-owned fallback require native boot integration.</small></article><article><strong>Rollback</strong><small>Rollback is not exposed as a browser action and is not implemented by this UI.</small></article><article><strong>Diagnostics</strong><small>No logs, identifiers, or host telemetry are collected.</small></article><article><strong>Self-healing</strong><small>MAPE-K planning/execution requires policy, audit, and bounded remediation design.</small></article></div><div class="notice">Do not enable update, repair, or rollback controls until signed metadata, boot-state durability, crash recovery, and architecture-specific fault tests pass.</div>');
}
function assistant() {
  return panel('<span class="eyebrow">5-SENSES AI</span><h2>Local-first cognitive workspace</h2><div class="feature-grid"><article><strong>Model status</strong><small>No model is loaded or queried.</small></article><article><strong>Speech interface</strong><small>Microphone and speech recognition are not accessed.</small></article><article><strong>Knowledge workspace</strong><small>No files or personal data are read.</small></article><article><strong>Tool boundary</strong><small>No commands, builds, or writes can be triggered.</small></article></div><div class="notice">A future integration must remain local-first, provenance-aware, and require explicit user approval before any write or privileged action.</div>');
}
const renderers={overview,applications,development,media,games,system,security,assistant};
function setView(id) {
  if(!views[id]) return;
  activeView=id;
  title.textContent=views[id].title;
  description.textContent=views[id].description;
  currentLabel.textContent=views[id].label;
  content.innerHTML=renderers[id]();
  document.querySelectorAll("[data-view]").forEach(el=>el.classList.toggle("selected",el.dataset.view===id));
}
document.addEventListener("click",event=>{
  const nav=event.target.closest("[data-view]");
  if(nav) { setView(nav.dataset.view); control.hidden=true; controlToggle.setAttribute("aria-expanded","false"); }
});
controlToggle.addEventListener("click",()=>{
  control.hidden=!control.hidden;
  controlToggle.setAttribute("aria-expanded",String(!control.hidden));
});
document.querySelector("#preview-toggle").addEventListener("click",()=>{
  paused=!paused;
  document.querySelector("#preview-toggle-icon").textContent=paused?"▶":"Ⅱ";
  document.querySelector("#preview-toggle-label").textContent=paused?"Resume workspace preview":"Pause workspace preview";
  document.querySelector("#preview-state").textContent=paused?"Preview paused locally":"Local UI state only";
  document.querySelector("#workspace").style.opacity=paused?".58":"1";
});
function openAbout(){about.showModal();control.hidden=true;controlToggle.setAttribute("aria-expanded","false");}
document.querySelector("#about-open").addEventListener("click",openAbout);
document.querySelector("#about-from-menu").addEventListener("click",openAbout);
document.querySelector("#about-sidebar").addEventListener("click",openAbout);
document.querySelector("#about-close").addEventListener("click",()=>about.close());
document.querySelector("#about-done").addEventListener("click",()=>about.close());
document.addEventListener("keydown",event=>{if(event.key==="Escape"){control.hidden=true;controlToggle.setAttribute("aria-expanded","false");}});
setView("overview");
