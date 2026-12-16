import http from 'node:http';
import {readFile} from 'node:fs/promises';
const types={html:'text/html; charset=utf-8',wasm:'application/wasm',js:'text/javascript',svg:'image/svg+xml',png:'image/png'};
http.createServer(async (req,res)=>{
  const file=req.url.split('?')[0].slice(1)||'index.html';
  try {
    if (!/^[a-z]+\.[a-z]+$/.test(file)) throw Error();
    const data=await readFile(new URL('../web/'+file,import.meta.url));
    res.writeHead(200,{'Content-Type':types[file.split('.')[1]]||'application/octet-stream','Cache-Control':'no-cache'});
    res.end(data);
  } catch {res.writeHead(404).end();}
}).listen(8080,'127.0.0.1',()=>console.log('Pocket Snake  http://127.0.0.1:8080'));
