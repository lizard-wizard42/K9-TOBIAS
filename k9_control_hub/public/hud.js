/* HUD da câmera: espelha, a 4 Hz, o que o painel já calcula (ping, Wi-Fi, comando de andar).
   Só lê o DOM; não envia nada ao robô. */
(function () {
  var $ = function (id) { return document.getElementById(id); };
  function set(el, txt, q) { if (el.textContent !== txt) el.textContent = txt; if (q !== undefined) el.setAttribute('data-q', q || ''); }
  // "Sinal bom" em vez de "-54 dBm": o número fica no title. Sem leitura (ou robô desligado), o selo some.
  function word(el, names, q, raw, live, T) {
    var name = live && names[q];
    el.hidden = !name;
    if (name) { set(el, T(name), q); if (el.title !== raw) el.title = raw; }
  }
  function bar(el, v) { v = Math.max(-1, Math.min(1, v || 0)); el.style.left = (v >= 0 ? 50 : 50 + v * 50) + '%'; el.style.width = Math.abs(v) * 50 + '%'; }
  function tick() {
    var pill = $('connPill'); if (!pill) return;
    var st = pill.getAttribute('data-state') || 'wait';
    $('hudLink').setAttribute('data-state', st);
    var T = function (k) { return window.K9I18n ? window.K9I18n.t(k) : k; };
    set($('hudLinkTxt'), T(st === 'online' ? 'Robô ligado' : 'Robô desligado'));
    var p = $('pingVal'), ping = $('pingPill'), r = $('rssiVal'), rp = $('rssiPill');
    var pv = p ? p.textContent.trim() : '-', rv = r ? r.textContent.trim() : '-';
    word($('hudPing'), window.K9Health.PING, ping ? ping.getAttribute('data-q') : '', pv, st === 'online', T);
    word($('hudRssi'), window.K9Health.SIGNAL, rp ? rp.getAttribute('data-q') : '', rv, st === 'online', T);
    var m = /F\s*([+-]?\d*\.?\d+)\s*\|\s*T\s*([+-]?\d*\.?\d+)/.exec(($('hudDrive') || {}).textContent || '');
    var f = m ? parseFloat(m[1]) : 0, t = m ? parseFloat(m[2]) : 0;
    bar($('hudBarF'), f); bar($('hudBarT'), t);
  }
  tick(); setInterval(tick, 250);
})();
