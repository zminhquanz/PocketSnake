import assert from 'node:assert/strict';
import {readFileSync} from 'node:fs';

const module = new WebAssembly.Module(readFileSync(new URL('../web/game.wasm', import.meta.url)));
const g = new WebAssembly.Instance(module).exports;
const profile = new Int32Array(g.memory.buffer, g.profile(), g.profileSize() / 4);
const key = (...actions) => actions.forEach(g.key);
function frame(width = 1120, height = 700, elapsed = 0) {
  const count = g.frame(elapsed, width, height);
  const data = new Float32Array(g.memory.buffer, g.buffer(), count * 12);
  assert(count < 4096 && data.every(Number.isFinite));
  return Array.from({length: count}, (_, i) => [...data.subarray(i * 12, i * 12 + 12)]);
}
const tap = (x, y) => {
  g.pointer(0, .5 + x * .93 / 440, .5 + y * .93 * 1.6 / 440);
  g.pointer(2, .5 + x * .93 / 440, .5 + y * .93 * 1.6 / 440);
};
const material = (commands, id) => commands.filter(command => command[6] === id);

g.init(123);
key(33);
frame();
tap(67, 41);
assert.equal(profile[42], 2, 'Options has a touch target for Low-poly');
key(4);
assert.equal(profile[42], 1, 'Left selects 3D');
key(4);
assert.equal(profile[42], 0, 'Left selects 2D');
key(2, 2, 6);
assert.equal(profile[42], 2, 'Right reaches Low-poly from 2D');
const saved = new Uint8Array(g.memory.buffer, g.playersData(), g.playersSize());
const reopened = new WebAssembly.Instance(module).exports;
new Uint8Array(reopened.memory.buffer, reopened.playersData(), saved.length).set(saved);
assert.equal(reopened.loadPlayers(123, saved.length), 1);
assert.equal(new Int32Array(reopened.memory.buffer, reopened.profile(), profile.length)[42], 2,
  'Low-poly survives a saved profile reload');

for (const [width, height] of [[1120, 700], [360, 740], [720, 720], [768, 1024], [844, 390]]) {
  const home = frame(width, height);
  for (const kind of [-46, -48, -49, -50]) assert(material(home, kind).length, `Low-poly home uses material ${kind}`);
  const faces = material(home, -51);
  assert(faces.length > 100, 'The home island has projected terrain and trees');
  const hero = material(home, -49).filter(q => q[7] % 4 === 1).at(-1);
  assert(hero && hero[2] * width > .054 * Math.min(width, height), 'The island stays prominent on tablets');
  const play = material(home,-50).find(q=>q[7]===19);
  assert(play && play[0]>=0 && play[1]>=0 && play[0]+play[2]<=1 && play[1]+play[3]<=1);
  for (const type of [0,2]) g.pointer(type,play[0]+play[2]/2,play[1]+play[3]/2);
  assert.equal(g.state(),3,'The Play triangle starts a run');
  const field = frame(width,height);
  assert(material(field,-51).length>100,'Rewind has scenery around the playable cells');
  const floor = material(field,-47)[0];
  const drift = .11*floor[2]*floor[5]/floor[4];
  assert(floor[0]>drift && floor[0]+floor[2]+drift<1, 'Both slanted board edges fit');
  key(20,21);
}

// A growing snake can hold its tail still while its head advances a full cell.
g.init(123);
key(9, 2);
for (let tick = 0; tick < 24; tick++) {
  const commands = frame(1120, 700, 50);
  const floor = material(commands, -47)[0];
  const body = material(commands, -49);
  for (let i = 1; i < body.length; i++) {
    const center = q => q[0] + q[2] / 2;
    assert(Math.abs(center(body[i]) - center(body[i - 1])) <= 1.05 * floor[2] / floor[4],
      'Low-poly segments stay connected during growth');
  }
}
key(20, 21);
profile[4] = 127;
profile[5] = 127;
profile[43] = 63;
g.init(123);
key(11, 29, 15);
const meadowTheme = material(frame(), -46).at(-1);
key(15);
const pillarTheme = material(frame(), -46).at(-1);
assert.notDeepEqual(meadowTheme, pillarTheme, 'Theme previews use distinct scenery palettes');
key(30);
const firstMap = material(frame(), -47)[0];
key(15);
const nextMap = material(frame(), -47)[0];
assert.notDeepEqual(firstMap, nextMap, 'Map previews have distinct board materials');
key(34, 15);
const pocket = material(frame(), -49);
key(15);
assert.notDeepEqual(material(frame(), -49), pocket, 'Skin previews show the selected geometry and color');
key(31);
const firstPower = material(frame(), -50);
key(15);
assert.notDeepEqual(material(frame(), -50), firstPower, 'Power previews identify the selected pickup');
key(6);

for (const mode of [0, 1]) {
  profile[9] = mode;
  g.init(123);
  key(9, 2);
  const commands = frame(1120, 700, 90);
  for (const kind of [-47, -49, -50]) assert(material(commands, kind).length, `Mode ${mode} uses ${kind}`);
  const before = g.state(3);
  key(33, 1, 1, 4);
  assert.equal(profile[42], 1, 'View can switch mid-run');
  key(2, 6);
  assert.equal(g.state(3), before, 'Switching view preserves the run');
}

console.log('PASS Low-poly options, profile reload, shop previews, Rewind and Arena');
