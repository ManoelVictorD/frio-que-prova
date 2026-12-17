#!/usr/bin/env python3
"""Frescor das dependencias PlatformIO (fechamento da quintupla 17/12).

O Dependabot nao tem ecossistema PlatformIO; sem este vigia, plataforma
e bibliotecas do firmware envelhecem em silencio (em 17/12/2026 o pin
estava em espressif32 6.10.0 com 9.0.0 publicado). Compara cada pin do
platformio.ini com a versao mais recente no registry oficial e falha
se houver mais nova — a atualizacao e decisao registrada, nao deriva.
"""
import json
import re
import sys
import urllib.request
from pathlib import Path

INI = Path(__file__).resolve().parent.parent / "firmware" / "platformio.ini"
# pin no .ini -> caminho no registry (owner/tipo/nome)
ALVOS = {
    "espressif32": "platformio/platform/espressif32",
    "OneWire": "paulstoffregen/library/OneWire",
    "DallasTemperature": "milesburton/library/DallasTemperature",
}


def versao_fixada(texto: str, nome: str) -> str:
    m = re.search(rf"{re.escape(nome)}@([0-9][0-9A-Za-z.\-]*)", texto)
    if not m:
        raise SystemExit(f"pin de {nome} nao encontrado no platformio.ini")
    return m.group(1)


def versao_mais_recente(caminho: str) -> str:
    req = urllib.request.Request(
        f"https://api.registry.platformio.org/v3/packages/{caminho}",
        headers={"User-Agent": "frio-que-prova-frescor"},
    )
    with urllib.request.urlopen(req, timeout=30) as resp:  # noqa: S310 (https fixo)
        dados = json.load(resp)
    return str(dados["version"]["name"])


def main() -> int:
    texto = INI.read_text(encoding="utf-8")
    desatualizados = []
    for nome, caminho in ALVOS.items():
        fixada = versao_fixada(texto, nome)
        recente = versao_mais_recente(caminho)
        estado = "atual" if fixada == recente else "DESATUALIZADO"
        print(f"{nome}: fixada {fixada} | registry {recente} | {estado}")
        if fixada != recente:
            desatualizados.append(nome)
    if desatualizados:
        print(f"Atualizar pins e revalidar build/testes: {', '.join(desatualizados)}")
        return 1
    return 0


if __name__ == "__main__":
    sys.exit(main())
