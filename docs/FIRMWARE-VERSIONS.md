# Versões independentes de firmware

O painel exibe a versão enviada por cada placa em **Seu robô**. As versões são definidas em `k9v2-1_firmware/src/firmware_version.h`; `firmwareVersion` identifica as pernas e `camFirmwareVersion` identifica a câmera no painel.

Verificação em 02/11/2026 (America/Sao_Paulo); a câmera foi atualizada depois, veja abaixo:

| Placa | Versão instalada | Validação |
| --- | --- | --- |
| Pernas ESP32 DevKit | 1.7.0 | OTA pelo IP direto concluída; /status e telemetria do hub confirmaram 1.7.0, atividade 0 e quatro ângulos comandados em 0°. Novas animações não foram acionadas fisicamente na validação. |
| ESP32-CAM | 1.0.14, revisão 14 | OTA pela rede concluída, reinício confirmado, `/status` com câmera pronta e captura HTTP 200 com JPEG válido. |

A versão 1.0.14 da câmera é enviada tanto em `/status` quanto na telemetria. O canal usado pelo painel foi verificado com `camFirmwareVersion: 1.0.14` e câmera online. O texto fixo `r12 · registrada` foi removido: sem versão recebida, o painel mostra **Não informado**.

O suporte OTA da ESP32-CAM foi confirmado por gravação real com `./ota.sh cam`. A atualização da câmera é independente da placa das pernas. Credenciais continuam no arquivo local ignorado `src/secrets.h`.

O estado de centro é uma confirmação pontual dos comandos enviados; os servos não fornecem leitura de posição mecânica. Comandos de movimento podem sair desse modo. O número MK3 identifica a marcha/modelo, não a versão de firmware.

## Câmera 1.0.15, revisão 15 (23/12/2026)

Gravada por OTA só na ESP32-CAM; as pernas não foram alteradas. Reinício, `/status`, câmera pronta e vídeo de 60 s sem queda confirmados.

- **Vídeo:** um atraso curto do Wi-Fi não derruba mais a transmissão (antes, qualquer quadro acima de 150 ms fechava a conexão). Cada queda agora fica no log com o motivo.
- **Volta automática:** o firmware novo só é confirmado depois de 30 s com Wi-Fi e uma imagem real. Se travar antes disso, ou não ficar saudável em 3 min, a placa volta à versão anterior. `/status` mostra `image_confirmed`.
- **Câmera:** o sensor é reiniciado após 2 falhas seguidas de captura, e tentado de novo a cada 30 s se não iniciar.
- **Wi-Fi:** reconexão a cada 30 s e reinício após 5 min sem rede. O ponto de acesso de emergência aberto sozinho e sem uso reinicia a cada 3 min para procurar a rede da casa.
- **OTA:** vídeo e luz desligam durante a gravação.
- **Log:** uma linha de estado a cada 30 s (antes 5 s), com contadores de vídeo; baixar o log não deixa mais a câmera sem responder ao hub.

As recuperações de sensor e de Wi-Fi foram compiladas e revisadas, mas não provocadas na placa.

## Pernas 1.8.0 (23/12/2026)

Gravada na placa das pernas por OTA em 23/12/2026: a placa reiniciou, voltou à rede e confirmou o firmware novo (`imageConfirmed: true`, `wifiDrops: 0`). A caminhada com esta versão ainda não foi testada. Compilada para o ESP32 DevKit, com testes nativos da lógica de rede, de confirmação e de movimento. A marcha principal não mudou.

- **Wi-Fi volta sozinho:** nova tentativa a cada 30 s. Depois de 3 min sem rede, a placa abre a rede de emergência. Se ninguém a usar por 2 min, procura a rede da casa por 20 s e volta a abrir a emergência se não achar. Nada disso reinicia a placa, e a procura espera o robô parar.
- **Volta automática:** o firmware novo só é confirmado após 30 s seguidos de rede. Sem isso em 3 min, a placa volta à versão anterior.
- **Retorno suave:** voltar ao centro, alinhar e testar servos viraram um deslize com velocidade limitada.
- **Log:** `/log` responde 503 enquanto o robô anda e não atrasa mais o PARAR.
- **Telemetria:** `boot`, `wifiDrops` e `imageConfirmed`, exibidos no quadro **Seu robô**.

A volta automática e a recuperação do Wi-Fi não foram provocadas na placa das pernas.

## Acesso físico indisponível
Em 02/11/2026, o usuário informou que não consegue mais conectar a placa por cabo. Esse impedimento deve ser considerado em futuras atualizações OTA: preservar a configuração de rede, partições e mecanismo OTA existentes; compilar e validar antes do envio, e confirmar versão e comunicação após reinício. A versão 1.7.0 foi instalada sem alterações nesses componentes. A primeira tentativa via nome não concluiu; a tentativa pelo IP direto retornou sucesso e versão confirmada. Nenhum novo OTA foi feito após o aviso do usuário.
