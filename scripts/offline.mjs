import {readFileSync,writeFileSync,mkdirSync} from 'node:fs';
import {gzipSync} from 'node:zlib';
const asset=file=>readFileSync(new URL('../web/'+file,import.meta.url));
const names=['game.wasm','atlas.bin','scene.wgsl','scene.frag','scene.vert','audio.bin',
  ...[...'abcdefghijkl'].map(c=>'audio'+c+'.ogg')];
const store=Object.fromEntries(names.map(n=>[n,gzipSync(asset(n)).toString('base64')]));
const source=asset('game.js').toString().replace("import {gameAudio} from './audio.js';",
  ()=>asset('audio.js').toString().replace('export function gameAudio','function gameAudio'));
const loader=`
const embedded=${JSON.stringify(store)};
async function fetchAsset(name,binary=false){
  const raw=atob(embedded[name]),bytes=new Uint8Array(raw.length);
  for(let i=0;i<raw.length;i++)bytes[i]=raw.charCodeAt(i);
  const response=new Response(new Blob([bytes]).stream().pipeThrough(new DecompressionStream('gzip')));
  return binary?response.arrayBuffer():response.text();
}
`;
const js=source.slice(0,source.indexOf('const fetchAsset'))+loader+source.slice(source.indexOf('function distortionIndex'));
const html=asset('index.html').toString()
  .replace('src="logo.png"','src="data:image/png;base64,'+asset('logo.png').toString('base64')+'"')
  .replace('href="icon.svg"','href="data:image/svg+xml;base64,'+asset('icon.svg').toString('base64')+'"')
  .replace('<script type="module" src="game.js"></script>',()=>'<script type="module">'+js+'</script>');
mkdirSync(new URL('../dist/',import.meta.url),{recursive:true});
writeFileSync(new URL('../dist/PocketSnake.html',import.meta.url),html);
