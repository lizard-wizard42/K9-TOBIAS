'use strict';
const test = require('node:test');
const assert = require('node:assert/strict');
const fs = require('node:fs');
const path = require('node:path');

const PUB = path.join(__dirname, '..', 'public');
const ler = f => fs.readFileSync(path.join(PUB, f), 'utf8');
const html = ler('index.html');
const css = ler('panel-layout.css');

test('PARAR é um botão só, fora dos painéis e fixo na tela', () => {
  assert.equal(html.match(/id="stopBtn"/g).length, 1);
  assert.match(html, /<\/header>\s*(?:<!--[\s\S]*?-->\s*)?<div class="stop-dock" id="stopDock">\s*<button[^>]*id="stopBtn"/);
  assert.match(css, /\.stop-dock\s*\{\s*position:fixed/);
  assert.match(css, /--stop-h:60px/);
  for (const alt of css.matchAll(/--stop-h:(\d+)px/g)) assert.ok(Number(alt[1]) >= 44, 'alvo de toque do PARAR menor que 44 px');
});

test('PARAR acompanha as janelas abertas', () => {
  assert.match(html, /<script src="\/stop-dock\.js"><\/script>/);
  assert.match(ler('stop-dock.js'), /dialog\[open\]/);
});

test('o painel não depende da internet para as fontes', () => {
  assert.doesNotMatch(html, /fonts\.(googleapis|gstatic)\.com/);
  const fontes = [...css.matchAll(/url\((\/assets\/fonts\/[^)]+)\)/g)].map(m => m[1]);
  assert.equal(fontes.length, 3);
  for (const f of fontes) assert.ok(fs.statSync(path.join(PUB, f)).size > 1000, f);
});

test('panel-layout.css vale por último', () => {
  assert.ok(html.indexOf('/panel-layout.css') > html.indexOf('/experience.css'));
});

test('o hub repassa os campos novos de saúde das pernas', () => {
  const srv = fs.readFileSync(path.join(__dirname, '..', 'server.js'), 'utf8');
  for (const campo of ['boot', 'wifiDrops', 'imageConfirmed']) assert.match(srv, new RegExp("['\"]?" + campo + "['\"]?"), campo);
});

test('robot-health traduz números em palavras', () => {
  const H = require('../public/robot-health.js');
  assert.equal(H.boot('power-on'), 'Ligado normalmente');
  assert.equal(H.boot('BROWNOUT (undervoltage)'), 'Faltou energia');
  assert.equal(H.boot('task watchdog'), 'Reiniciou por erro');
  assert.equal(H.boot(undefined), 'Não informado');
  assert.equal(H.reply('BUSY'), 'O robô está ocupado. Tente de novo.');
  assert.equal(H.reply('ERR'), 'O robô não aceitou o comando.');
});
