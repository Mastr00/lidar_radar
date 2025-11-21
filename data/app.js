const ws = new WebSocket(`ws://${location.host}/ws`);
const c2 = document.getElementById('r2d'), ctx2 = c2.getContext('2d');
const c3 = document.getElementById('r3d'), ctx3 = c3.getContext('2d');
const W2 = 700, H2 = 600, W3 = 700, H3 = 600;
c2.width = W2; c2.height = H2; c3.width = W3; c3.height = H3;

let blips = [], pts = [];
const audio = new AudioContext();
let lastBeep = 0;

function beep(f) {
  if(Date.now() - lastBeep < 100) return; // Throttle beeps
  lastBeep = Date.now();
  const o = audio.createOscillator(), g = audio.createGain();
  o.frequency.value = f;
  o.connect(g); g.connect(audio.destination);
  g.gain.setValueAtTime(0.08, audio.currentTime);
  g.gain.exponentialRampToValueAtTime(0.01, audio.currentTime + 0.04);
  o.start(); o.stop(audio.currentTime + 0.05);
}

ws.onmessage = e => {
  const dist = JSON.parse(e.data);
  let closest = 400;
  
  // Vider les anciens points pour éviter accumulation
  blips.length = 0;
  pts.length = 0;
  
  for(let i = 0; i < 64; i++) {
    const d = dist[i];
    if(d <= 0) continue;
    
    const col = i % 8, row = Math.floor(i / 8);
    const ah = (col - 3.5) * 5.6;
    const av = (row - 3.5) * 5.6;
    
    // 2D radar
    const angle = 90 + ah;
    const r = d / 400 * 230;
    const rad = (180 - angle) * Math.PI / 180;
    blips.push({
      x: 350 + r * Math.cos(rad),
      y: 520 - r * Math.sin(rad),
      d: d
    });
    
    // 3D point cloud
    const ahRad = ah * Math.PI / 180;
    const avRad = av * Math.PI / 180;
    pts.push({
      x: d * Math.sin(ahRad),
      y: -d * Math.sin(avRad),
      z: d * Math.cos(ahRad) * Math.cos(avRad),
      d: d
    });
    
    if(d < closest) closest = d;
  }
  
  if(closest < 400) beep(800 + (400 - closest) * 2);
};

function draw2D() {
  ctx2.fillStyle = 'rgba(5,8,5,0.4)';
  ctx2.fillRect(0, 0, W2, H2);
  
  // Grille
  ctx2.strokeStyle = '#3a5028';
  ctx2.lineWidth = 1;
  for(let i = 1; i <= 4; i++) {
    ctx2.beginPath();
    ctx2.arc(350, 520, 230 * i / 4, Math.PI, 0);
    ctx2.stroke();
  }
  
  // Balayage
  const t = Date.now() / 30 % 180;
  const sr = (180 - t) * Math.PI / 180;
  ctx2.strokeStyle = 'rgba(180,200,100,0.6)';
  ctx2.lineWidth = 2;
  ctx2.beginPath();
  ctx2.moveTo(350, 520);
  ctx2.lineTo(350 + 230 * Math.cos(sr), 520 - 230 * Math.sin(sr));
  ctx2.stroke();
  
  // Blips
  for(let b of blips) {
    const h = 120 - b.d / 400 * 60;
    ctx2.fillStyle = `hsl(${h},80%,50%)`;
    ctx2.beginPath();
    ctx2.arc(b.x, b.y, 5, 0, Math.PI * 2);
    ctx2.fill();
  }
  
  requestAnimationFrame(draw2D);
}

function draw3D() {
  ctx3.fillStyle = 'rgba(4,6,4,0.25)';
  ctx3.fillRect(0, 0, W3, H3);
  
  ctx3.save();
  ctx3.translate(350, 300);
  
  // Grille simplifiée
  ctx3.strokeStyle = 'rgba(60,80,40,0.25)';
  ctx3.lineWidth = 1;
  
  for(let i = -3; i <= 3; i++) {
    ctx3.beginPath();
    ctx3.moveTo(-250, i * 40);
    ctx3.lineTo(250, i * 40);
    ctx3.stroke();
  }
  
  for(let i = -6; i <= 6; i++) {
    ctx3.beginPath();
    ctx3.moveTo(i * 40, -150);
    ctx3.lineTo(i * 40, 150);
    ctx3.stroke();
  }
  
  // Point capteur
  ctx3.fillStyle = 'rgba(255,100,0,0.4)';
  ctx3.beginPath();
  ctx3.arc(0, 0, 3, 0, Math.PI * 2);
  ctx3.fill();
  
  // Points 3D
  for(let p of pts) {
    const depthScale = 1 - (p.z / 400);
    const size = 6 + depthScale * 6;
    const hue = 120 - (p.z / 400) * 120;
    
    ctx3.fillStyle = `hsl(${hue}, 90%, 60%)`;
    ctx3.shadowBlur = 15 * depthScale;
    ctx3.shadowColor = `hsla(${hue}, 90%, 60%, 0.5)`;
    
    ctx3.beginPath();
    ctx3.arc(p.x, p.y, size, 0, Math.PI * 2);
    ctx3.fill();
    
    ctx3.shadowBlur = 0;
  }
  
  // Connexions optimisées (seulement points proches)
  ctx3.lineWidth = 1;
  for(let i = 0; i < pts.length; i++) {
    const p1 = pts[i];
    for(let j = i + 1; j < pts.length; j++) {
      const p2 = pts[j];
      const dx = p1.x - p2.x;
      const dy = p1.y - p2.y;
      const dz = Math.abs(p1.z - p2.z);
      const dist = Math.sqrt(dx*dx + dy*dy);
      
      if(dist < 50 && dz < 25) {
        const hue = 120 - (p1.z / 400) * 120;
        ctx3.strokeStyle = `hsla(${hue}, 70%, 50%, 0.2)`;
        ctx3.beginPath();
        ctx3.moveTo(p1.x, p1.y);
        ctx3.lineTo(p2.x, p2.y);
        ctx3.stroke();
      }
    }
  }
  
  ctx3.restore();
  requestAnimationFrame(draw3D);
}

draw2D();
draw3D();