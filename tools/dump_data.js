// Lê data/data.js (o arquivo original, sem alterações) e imprime os dados em JSON.
const fs = require('fs');
const path = require('path');
const file = process.argv[2] || path.join(__dirname, '..', 'data', 'data.js');
const src = fs.readFileSync(file, 'utf8');
const dados = new Function(src + '\nreturn {NODES,CASES,LETTERS,BLOCKS,CARTILHA};')();
process.stdout.write(JSON.stringify(dados));
