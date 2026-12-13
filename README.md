------ Potion Sort - Alquimista -------

Jogo de quebra-cabeça *Potion Sort* feito em C para rodar no terminal / Trabalho prático da disciplina BCC201 - Introdução à Programação (UFOP)

- Sobre o jogo

Você precisa organizar as poções nos frascos até que cada frasco tenha só uma cor (4 unidades) ou esteja vazio.

- Funcionalidades

- Três níveis de dificuldade (fácil, médio e difícil), com quantidade de cores e frascos diferentes
- Tabuleiro gerado aleatoriamente a cada partida, sempre com frascos vazios para movimentar
- Salvar e carregar partidas em arquivos `.potion`
- Ranking dos 10 melhores salvo em `ranking.rnk`, ordenado por menos movimentos (desempate pela maior dificuldade)
- Cores e formatação no terminal usando códigos ANSI
- Matriz do tabuleiro alocada dinamicamente conforme o nível

- Como compilar e executar

É preciso ter o GCC instalado

```bash
gcc -o potion potion.c
./potion
