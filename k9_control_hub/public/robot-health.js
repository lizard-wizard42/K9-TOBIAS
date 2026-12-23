'use strict';
// Saúde do robô em palavras simples. O número técnico continua nas Configurações e no "title" do selo da câmera.
(function (root) {
  const SIGNAL = Object.freeze({ good: 'Sinal bom', mid: 'Sinal médio', bad: 'Sinal fraco' });
  const PING = Object.freeze({ good: 'Resposta rápida', mid: 'Resposta normal', bad: 'Resposta lenta' });

  // Motivo do último início, a partir do campo "boot" da telemetria (k9ResetReason() no firmware das pernas 1.8.0+).
  function boot(reason) {
    const r = typeof reason === 'string' ? reason : '';
    if (/^(power-on|external reset|deep sleep)$/.test(r)) return 'Ligado normalmente';
    if (r === 'software restart') return 'Reinício normal';
    if (/^BROWNOUT/.test(r)) return 'Faltou energia';
    if (/PANIC|watchdog/.test(r)) return 'Reiniciou por erro';
    return 'Não informado';
  }

  // Resposta curta da placa (OK, ERR, BUSY, ACK_H, ERR_G…) virando frase.
  function reply(text) {
    const r = String(text || '').trim();
    if (/^BUSY$/i.test(r)) return 'O robô está ocupado. Tente de novo.';
    if (/^(OK|ACK(_\w+)?)$/i.test(r)) return 'O robô recebeu o comando.';
    if (/^ERR(_\w+)?$/i.test(r)) return 'O robô não aceitou o comando.';
    return 'Robô: ' + r;
  }

  const api = Object.freeze({ SIGNAL, PING, boot, reply });
  if (typeof module !== 'undefined' && module.exports) module.exports = api;
  if (root) root.K9Health = api;
})(typeof window !== 'undefined' ? window : null);
