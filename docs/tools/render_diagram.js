// Renders docs/planned_classes.puml to docs/planned_classes.png.
//
// The full diagram is too large for the PlantUML server, so it is split at its
// "' ====" section headers, each panel is rendered separately, and stitch.ps1
// combines the panels into one image.
//
// Usage (from anywhere):  node docs/tools/render_diagram.js
// Needs: Node.js 18+ (built-in fetch) and Windows PowerShell (for stitch.ps1).
// Note: the diagram text is sent to https://www.plantuml.com to be rendered.

const fs = require('fs');
const os = require('os');
const path = require('path');
const zlib = require('zlib');
const { execFileSync } = require('child_process');

const DOCS = path.resolve(__dirname, '..');
const SOURCE = path.join(DOCS, 'planned_classes.puml');
const OUTPUT = path.join(DOCS, 'planned_classes.png');
const SERVER = 'https://www.plantuml.com/plantuml';
const DPI = 70;   // higher values push the widest panels past the server's 4096 px limit

// Panels: file name, title, and the section titles (from "' <Title>" headers) they contain.
const PANELS = [
  ['p1_legend', 'Legend', ['legend']],
  ['p2_campaign', 'Campaign, persistence and content', ['Campaign + persistence', 'Content']],
  ['p3_enums', 'Shared enums', ['Shared enums']],
  ['p4_mechanics', 'Mechanics: dice and rulesets', ['Mechanics: dice + ruleset']],
  ['p5_characters', 'Characters', ['Characters']],
  ['p6_items', 'Items, effects and inventory', ['Items']],
  ['p7_combat', 'Combat', ['Combat']],
  ['p8_places', 'Places and roads', ['Places and roads']],
  ['p9_biomes', 'Biomes and time', ['Biomes and time']],
  ['p10_menu', 'Screens: menu and editor', ['Screens: menu and editor']],
  ['p11_play', 'Screens: playing', ['Screens: playing']],
  ['p12_widgets', 'Widgets', ['Widgets']],
];

// Split the source into sections keyed by their header title.
// Each line keeps its line number in the .puml, so errors can point back to it.
function splitSections(text) {
  const lines = text.split(/\r?\n/);
  const start = lines.indexOf('hide empty members') + 1;
  const end = lines.lastIndexOf('@enduml');
  const sections = new Map();
  let title = 'legend';
  sections.set(title, []);
  for (let i = start; i < end; i++) {
    if (/^' =+$/.test(lines[i]) && /^' \S/.test(lines[i + 1] || '')) {
      title = lines[i + 1].slice(2).trim();
      sections.set(title, []);
      i += 2;   // skip the title line and the closing ==== line
      continue;
    }
    sections.get(title).push({ text: lines[i], source: i + 1 });
  }
  return sections;
}

// PlantUML's URL encoding: raw deflate + its own base64 alphabet.
function encode(text) {
  const data = zlib.deflateRawSync(Buffer.from(text, 'utf8'), { level: 9 });
  const a = '0123456789ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz-_';
  let out = '';
  for (let i = 0; i < data.length; i += 3) {
    const b1 = data[i], b2 = data[i + 1] ?? 0, b3 = data[i + 2] ?? 0;
    out += a[b1 >> 2] + a[((b1 & 3) << 4) | (b2 >> 4)] + a[((b2 & 15) << 2) | (b3 >> 6)] + a[b3 & 63];
  }
  return out;
}

async function main() {
  const sections = splitSections(fs.readFileSync(SOURCE, 'utf8'));
  const workDir = fs.mkdtempSync(path.join(os.tmpdir(), 'campaignforge-uml-'));
  let failed = false;

  for (const [file, title, parts] of PANELS) {
    const missing = parts.filter(p => !sections.has(p));
    if (missing.length) throw new Error(`${file}: section(s) not found in the .puml: ${missing.join(', ')}`);

    const header = ['@startuml',
      'skinparam classAttributeIconSize 0', 'skinparam linetype ortho', 'hide empty members',
      `skinparam dpi ${DPI}`, 'skinparam titleFontSize 22', 'skinparam titleFontStyle bold',
      `title ${title}`];
    const content = parts.flatMap(p => sections.get(p));
    const puml = [...header, ...content.map(l => l.text), '@enduml', ''].join('\n');

    const response = await fetch(`${SERVER}/png/${encode(puml)}`);
    const error = response.headers.get('x-plantuml-diagram-error');
    if (!response.ok || error) {
      // The server reports a 1-based line in the panel; map it back to the .puml.
      const panelLine = Number(response.headers.get('x-plantuml-diagram-error-line'));
      const line = content[panelLine - header.length - 1];
      const where = line ? `planned_classes.puml line ${line.source}: ${line.text.trim()}` : `panel line ${panelLine}`;
      console.error(`${file}: ${error || response.status}\n  at ${where}`);
      failed = true;
      continue;
    }
    const png = Buffer.from(await response.arrayBuffer());
    fs.writeFileSync(path.join(workDir, `${file}.png`), png);
    const width = png.readUInt32BE(16), height = png.readUInt32BE(20);
    const warning = width >= 4096 || height >= 4096 ? '  WARNING: hit the 4096 px limit, panel is cut off' : '';
    console.log(`${file}: ${width} x ${height}${warning}`);
  }

  if (failed) {
    console.error('Not stitching: fix the errors above first.');
    process.exit(1);
  }

  execFileSync('powershell', ['-NoProfile', '-ExecutionPolicy', 'Bypass', '-File',
    path.join(__dirname, 'stitch.ps1'), '-Dir', workDir, '-Out', OUTPUT], { stdio: 'inherit' });
  fs.rmSync(workDir, { recursive: true, force: true });
}

main().catch(err => { console.error(err.message); process.exit(1); });
