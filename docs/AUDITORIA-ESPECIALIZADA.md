# Auditoria especializada — AUD-01 a AUD-09 (baseline A98–A106)

Re-verificação na auditoria recorrente mecânica de 17/12/2026 sobre o
HEAD base `21e8ce6` e o commit desta correção (canário A49 plantado,
axe-core real, regressão visual com baseline pixelmatch, performance
budget com ratchet, estado carregando). Auditor que reprova corrige
na mesma passada: o axe encontrou violação séria
`scrollable-region-focusable` no dossiê — corrigida com tabindex e
aria-label, re-rodada com 0 violações.

| Auditor | Veredito | Evidência |
|---|---|---|
| AUD-01 Design/personalidade | PASSA | Folha de contato textual do lote: cnh-no-prazo = placa verde sobre asfalto; consignado-vivo = petróleo+coral com termômetro; pix-automatico-pronto = menta+uva com calendário; matricula-prazo-api = caderno pautado; mcp-versao-segura = café com ficha. Aqui é gelo azul-claro + branco neve + vermelho de excursão, gráfico contínuo com faixa 2–8 °C sombreada e dossiê lateral monoespaçado — diferenciação estrutural, não só paleta |
| AUD-02 Layout visual | PASSA | Screenshots desktop 1280×800, tablet 768×1024 e mobile 390×844 olhados (baselines `web/tests/visual-baselines/`); rubrica: zero sobreposição, zero corte, zero overflow horizontal, diff visual 0,000% local contra a baseline |
| AUD-03 UX/navegação | PASSA | Percurso escolher cenário → gráfico/faixa → números → dossiê → exportar exercitado no console-check e no gate visual; estados carregando (skeleton aria-busy), vazio (nenhuma excursão/sem leitura, com próxima ação) e excursão nomeados |
| AUD-04 Acessibilidade/performance | PASSA | Axe-core real 0 violações critical/serious nos 3 viewports após correção do dossiê focável; contraste dos tokens ≥ 4,5:1 medido; performance budget JS+CSS 15.792 bytes medidos (teto 18.200, ratchet +15%) |
| AUD-05 Front-end | PASSA | Console zero com interação (troca de cenários), zero innerHTML com dado do usuário, lint+typecheck verdes, gráfico com aria-label da faixa e estados extremos (sensor falhando) testados |
| AUD-06 Back-end | PASSA | Superfície firmware/webhook auditada: ESP32+DS18B20 com registro NVS, webhook só local assinado HMAC fail-closed sem credencial embutida, Unity nativo 11/11 e build ESP32 no CI; gaps de hardware nomeados com dono/prazo na matriz, nunca silenciados |
| AUD-07 Full-stack | PASSA | Mesmo motor no firmware e no simulador web (cenário → excursões → dossiê txt/csv/json), contrato do webhook documentado em `docs/whatsapp.md`, suíte do simulador 20 testes verdes com fuzz de 10 mil séries |
| AUD-08 Arsenal/referências | PASSA | Referência→decisão→evidência: rede de frio 2–8 °C (Ministério da Saúde/OMS) → faixa sombreada e selo (`DESIGN.md`); dossiê de prova → lateral monoespaçado exportável; template de nascimento → matriz de 40 camadas (`docs/MATRIZ-TESTES.md`) |
| AUD-09 Cético independente | PASSA | Refutação tentada: excursão inventada? Não — cenário determinístico com relógio congelado no gate, buraco de sensor contado, aviso honesto de não substituir monitoramento regulado; canário A49 plantado em 17/12/2026 por leitura de arquivo, URL nunca acessada; HIL em bancada segue GAP nomeado com prazo, não PASSA disfarçado |
