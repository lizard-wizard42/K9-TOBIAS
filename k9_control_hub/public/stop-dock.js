'use strict';
// PARAR sempre à mão: uma janela modal (<dialog>) deixa todo o resto da página inerte, então a barra do Parar
// entra na janela aberta e volta para o lugar quando ela fecha. É o mesmo botão, com os mesmos eventos.
(function () {
  const dock = document.getElementById('stopDock');
  if (!dock || typeof MutationObserver === 'undefined') return;
  const home = document.createComment('stop-dock-home');
  dock.before(home);
  const abertas = [];                                    // na ordem de abertura: a última fica por cima
  function acomodar() {
    for (let i = abertas.length - 1; i >= 0; i--) if (!abertas[i].open || !abertas[i].isConnected) abertas.splice(i, 1);
    document.querySelectorAll('dialog[open]').forEach(d => { if (!abertas.includes(d)) abertas.push(d); });
    const topo = abertas[abertas.length - 1];
    if (topo) { if (dock.parentNode !== topo) topo.append(dock); }
    else if (home.nextSibling !== dock) home.after(dock);
  }
  new MutationObserver(acomodar).observe(document.body, { subtree: true, attributes: true, attributeFilter: ['open'] });
  acomodar();
})();
