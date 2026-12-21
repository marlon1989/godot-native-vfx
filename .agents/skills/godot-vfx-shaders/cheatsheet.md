# Decisões rápidas

| Se a intenção é… | Comece por… | Confirme com… |
|---|---|---|
| Padrão colado à peça | UV local | Transladar a peça sem deslize interno |
| Ruído fixo no ambiente | Posição mundial | Mover o objeto através do campo |
| Grade do monitor ou vinheta | UV da tela | Mover a câmera sem deslocar a grade |
| Profundidade falsa sob a superfície | Vista em tangente e máscara de profundidade | Borda imóvel e interior móvel |
| Alterar contorno geométrico | Vértice ou CPU | Silhueta e subdivisões |
| Alterar só cobertura interna | Fragmento ou máscara | Alpha isolado sobre fundo contrastante |
| Órbita do escudo plano | Borda em UV | Alinhamento do brilho com o desenho |
| Realce em superfície curva | Fresnel com N e V no mesmo espaço | Máscara cresce nas vistas rasantes |
| Partícula estática exportável | PNG e material padrão | Igualdade após exportação |
| Repetir textura com máscara fixa | `godot_scroll` | Ambos os canais vermelhos |
| Desaparecer com ruído no alpha | Limiar espacial e transição suave | Observe alpha, pois o dissolve atual só o atenua globalmente |
| Colorir a imagem já desenhada | Pós de tela | Verifique suporte no destino |

## Ordem das decisões

- **Blocos em toda a imagem** → compare resolução interna e canvas exibido antes de trocar texturas.
- **Blocos só no sprite** → isole alpha e verifique tamanho após carga antes de aumentar resolução.
- **Blocos só no halo** → desligue glow e reative níveis, mantendo a resolução.
- **Cor divergente** → confira canal, decodificação, tintura, alpha, blend e saída nessa ordem.
- **Divergência após pausa** → compare tempo global e frame local antes de ajustar velocidade.
- **Resultado só na Web** → teste precisão e recursos float antes de mexer nos presets.
- **Assinatura confere e visual diverge** → compare as equações, valores padrão, rotação e cena. A reimportação só classifica pelos nomes.

## Testes de limite

- Ponto com W = 1 acompanha a translação. Direção com W = 0 mantém a orientação sob translação pura.
- Em `mix(a,b,t)`, force 0, 0,5 e 1. Em `smoothstep`, mantenha limites crescentes. Para inverter use o complemento.
- Verifique denominador zero em segmento, raio, distância de fade e normalização. Teste centro, limite e exterior.
- Em superfície linear, 0,5 sRGB vira aproximadamente 0,214. Alpha permanece inalterado.
- No projeto, confira os limites ativos de [paridade](references/glsl-gdshader-parity.md) antes de declarar um parâmetro exportável.
