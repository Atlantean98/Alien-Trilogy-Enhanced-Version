"""Write languages/pt-BR.txt, the Brazilian Portuguese language pack (see tools/pack_builder.py).

Usage: python tools/build_portuguese_pack.py
"""
from pack_builder import write_pack

LEVELS = {
    "Entrance": "Entrada", "Outer Complex": "Complexo externo", "Recreation Rooms": "Salas de recreação", "Medical Lab": "Laboratório médico",
    "Garage": "Garagem", "Atmosphere Processor": "Processador atmosférico", "Atmosphere Basement": "Subsolo atmosférico",
    "Atmosphere Sub-level": "Subnível atmosférico", "Queen's Lair": "Covil da Rainha", "Queen's Lair 1": "Covil da Rainha 1",
    "Queen's Lair 2": "Covil da Rainha 2", "Queen's Lair 3": "Covil da Rainha 3", "Ammunition Dump": "Depósito de munição",
    "Ammunition Dump 2": "Depósito de munição 2", "Ammunition Dump 3": "Depósito de munição 3", "Security Catwalks": "Passarelas de segurança",
    "Living Quarters": "Alojamentos", "Canteen": "Refeitório", "Meeting Tower": "Torre de reuniões", "Leadworks": "Fundição de chumbo",
    "Mining and Smelting": "Mineração e fundição", "Furnace Controls": "Controle dos fornos", "Lead Mould": "Molde de chumbo",
    "Tunnels and Ducts": "Túneis e dutos", "Tunnels and Ducts 1": "Túneis e dutos 1", "Tunnels and Ducts 2": "Túneis e dutos 2",
    "Tunnels": "Túneis", "Canyons and Catacombs": "Cânions e catacumbas", "Secrets": "Segredos", "Drop Lifts": "Elevadores de carga",
    "Egg Chambers": "Câmaras de ovos", "Inorganics 1": "Inorgânicos 1", "Inorganics 2": "Inorgânicos 2", "Pilot's Chamber": "Câmara do piloto",
}
ARENAS = {"Colony Hive": "Colmeia da colônia", "Foundry Lair": "Covil da fundição", "Derelict Lair": "Covil da nave abandonada"}
DIFFICULTIES = {"Acid Reign": "Reinado do ácido", "Raging Terror": "Terror furioso", "Xenomania": "Xenomania"}

UI = {
    "Split-screen": "Tela dividida",
    "Play the campaign or either Survival mode with a friend on this PC.": "Jogue a campanha ou um dos modos Sobrevivência com um amigo neste PC.",
    "All 35 missions in order, with a save of its own.": "Todas as 35 missões em ordem, com um save próprio.",
    "New campaign": "Nova campanha",
    "Start the split-screen campaign from the first mission.": "Comece a campanha em tela dividida pela primeira missão.",
    "Return to main menu": "Voltar ao menu principal",
    "Mission #.#.#": "Missão #.#.#",
    "Keyboard and mouse": "Teclado e mouse",
    "Connect a controller": "Conecte um controle",
    "or keyboard and mouse": "ou teclado e mouse",
    "PLAYER #": "JOGADOR #",
    "Connect a controller for player #.": "Conecte um controle para o jogador #.",
    "Player #'s controller disconnected": "Controle do jogador # desconectado",
    "The split-screen save could not be read.": "Não foi possível ler o save da tela dividida.",
    "Player # kills": "Abates jogador #",
    "Player # deaths": "Mortes jogador #",
    "Squad lost - mission restarted": "Esquadrão perdido - missão reiniciada",
    "Teammate shared": "Compartilhado pelo parceiro",
    "Multiplayer": "Multijogador", "Play the campaign or Survival with a friend.": "Jogue a campanha ou o modo Sobrevivência com um amigo.",
    "Dump textures: On": "Extrair texturas: sim", "Dump textures: Off": "Extrair texturas: não",
    "Saves each texture the game draws to the textures\\dump folder as a PNG, with an index.txt. Edit them, copy the folder to textures\\<any name>, then turn on HD textures to play with yours. Needs a GPU renderer, except for the HUD's art (hud-*.png), which every renderer draws.": "Salva cada textura que o jogo desenha como PNG na pasta textures\\dump, com um index.txt. Edite-as, copie a pasta para textures\\<qualquer nome> e ative as texturas HD para jogar com as suas. Precisa de um renderizador por GPU. Exceto a arte do HUD (hud-*.png), que todo renderizador desenha.",
    "Dumping textures requires DirectX 11, DirectX 12 or Vulkan": "Extrair texturas precisa de DirectX 11, DirectX 12 ou Vulkan",
    "Strafing: Original": "Passo lateral: original", "Strafing: Full speed": "Passo lateral: velocidade total",
    "Original: as on the PlayStation, pressing left or right while moving forward slows you to half speed. Full speed: you keep your forward speed at an angle. Strafing straight sideways and walking backwards stay at half speed.": "Original: como no PlayStation, apertar esquerda ou direita enquanto avança reduz você à metade da velocidade. Velocidade total: você mantém a velocidade na diagonal. O passo lateral puro e andar para trás continuam na metade da velocidade.",
    "This replay was recorded on Windows and can only be played there.": "Este replay foi gravado no Windows e só pode ser reproduzido lá.",
    "Bullet speed: Original": "Velocidade dos tiros: original", "Bullet speed: Fast": "Velocidade dos tiros: rápida", "Bullet speed: Instant": "Velocidade dos tiros: instantânea",
    "Map: Original": "Mapa: original", "Map: Always": "Mapa: sempre", "Minimap: Off": "Minimapa: desligado", "Minimap: On": "Minimapa: ligado",
    "Render resolution: Full": "Resolução de renderização: Completa", "Render resolution: 1/2": "Resolução de renderização: 1/2", "Render resolution: 1/3": "Resolução de renderização: 1/3", "Render resolution: 1/4": "Resolução de renderização: 1/4", "Render resolution: 1/6": "Resolução de renderização: 1/6", "Render resolution: Original (240 lines)": "Resolução de renderização: Original (240 linhas)", "Integer scaling: On": "Escala inteira: ligada", "Integer scaling: Off": "Escala inteira: desligada", "PS1 wobble: On": "Tremor do PS1: ligado", "PS1 dithering: On": "Pontilhado do PS1: Ligado", "PS1 dithering: Off": "Pontilhado do PS1: Desligado", "Scanlines: On": "Linhas de varredura: Ligadas", "Scanlines: Off": "Linhas de varredura: Desligadas", "Scanline strength: 10%": "Intensidade das linhas: 10%", "Scanline strength: 20%": "Intensidade das linhas: 20%", "Scanline strength: 30%": "Intensidade das linhas: 30%", "Scanline strength: 40%": "Intensidade das linhas: 40%", "Scanline strength: 50%": "Intensidade das linhas: 50%", "Scanline strength: 60%": "Intensidade das linhas: 60%", "Scanline strength: 70%": "Intensidade das linhas: 70%", "Scanline strength: 80%": "Intensidade das linhas: 80%", "Scanline strength: 90%": "Intensidade das linhas: 90%", "Scanline strength: 100%": "Intensidade das linhas: 100%", "PS1 wobble: Off": "Tremor do PS1: desligado", "Draw the 3D world at a whole fraction of the screen for a chunkier look, every pixel the same size; the HUD stays sharp. Original draws 240 lines, as the PlayStation did.": "Desenha o mundo 3D em uma fração inteira da tela para um visual mais pixelado, com todos os pixels do mesmo tamanho; o HUD continua nítido. Original desenha 240 linhas, como o PlayStation.", "With Original render resolution, enlarge the picture by a whole number so every pixel is the same size, with black borders.": "Com a resolução Original, amplia a imagem por um número inteiro para que todos os pixels tenham o mesmo tamanho, com bordas pretas.", "Snap corners to the PlayStation's pixel grid and map textures without perspective, so polygons jitter and warp as on the original.": "Encaixa os vértices na grade de pixels do PlayStation e aplica as texturas sem perspectiva, para que os polígonos tremam e se deformem como no original.",
    "Shade with the PlayStation's 4x4 dither pattern in 15-bit colour, for its grainy, cross-hatched gradients. The HUD stays clean.": "Sombreia com o padrão de pontilhado 4x4 do PlayStation em cores de 15 bits, para seus degradês granulados e quadriculados. O HUD continua limpo.",
    "Dark lines between the original's 240, as an OSSC shows the PlayStation's picture on a modern screen. No tube curve or colour stripes: for those, use the CRT filter.": "Linhas escuras entre as 240 originais, como um OSSC mostra a imagem do PlayStation numa tela moderna. Sem curvatura de tubo nem listras de cor: para isso, use o filtro CRT.",
    "How dark the gaps between scanlines are: 10% is faint, 100% black.": "O quão escuros são os espaços entre as linhas de varredura: 10% é leve, 100% preto.",
    "A square map in the top-left corner that turns with you, like a small pause map: under mist where you haven't been, unless you have the Auto Mapper or Map: Always. Pickup messages move down below it.":
        "Um mapa quadrado no canto superior esquerdo que gira com você, como um pequeno mapa de pausa: sob névoa onde você ainda não esteve, a menos que tenha o Auto Mapper ou Mapa: sempre. As mensagens de itens descem para baixo dele.",
    "Original: as on the PlayStation, the map (Pause > Mission, or the Auto Mapper key) is under mist that clears as you explore, and the level's Auto Mapper shows it all. Always: the whole level's map is there from the start.":
        "Original: como no PlayStation, o mapa (Pausa > Missão, ou a tecla Auto Mapper) fica sob uma névoa que se dissipa conforme você explora, e o Auto Mapper da fase mostra tudo. Sempre: o mapa da fase inteira está lá desde o início.",
    "Item timers: Off": "Temporizadores de itens: não", "Item timers: On": "Temporizadores de itens: sim",
    "On: while acid boots, the shoulder lamp or night vision goggles are working, the HUD shows how long each has left, under Charge and Armor. Off: as on the PlayStation, nothing shows how long they last.":
        "Sim: enquanto as botas antiácido, a lanterna de ombro ou os óculos de visão noturna funcionam, o HUD mostra quanto tempo resta, abaixo de Carga e Armadura. Não: como no PlayStation, nada mostra quanto duram.",
    "HUD backing: Original": "Fundo do HUD: original", "HUD backing: Hidden": "Fundo do HUD: oculto",
    "Original: the health and ammo panels have their dark backing, as on the PlayStation. Hidden: only the numbers and bars are drawn, so you see the game behind them.":
        "Original: os painéis de saúde e munição têm o fundo escuro, como no PlayStation. Oculto: só os números e as barras são desenhados, e você vê o jogo por trás.",
    "Shot aim: Original": "Mira: original", "Shot aim: Crosshair": "Mira: centro da tela",
    "Original: as on the PlayStation, your rounds leave from below your eye, so at a distance they hit enemies' legs. Crosshair: they leave from eye height and fly through the middle of the screen, so they hit what you aim at. Off in online co-op.": "Original: como no PlayStation, seus tiros saem abaixo dos seus olhos e, de longe, acertam as pernas dos inimigos. Centro da tela: eles saem na altura dos olhos e passam pelo centro da tela, então acertam onde você mira. Desligado no co-op online.",
    "How fast your own rounds fly. Original: as on the PlayStation. Fast: twice as fast. Instant: they hit at once. Range and damage stay the same; enemy shots, grenades and the flamethrower are unchanged. Off in online co-op.": "A velocidade dos seus próprios tiros. Original: como no PlayStation. Rápida: duas vezes mais rápido. Instantânea: acertam na hora. O alcance e o dano não mudam; tiros inimigos, granadas e o lança-chamas continuam iguais. Desativado no cooperativo online.",
    "Death March": "Marcha da morte", "Xenomania with no HUD: no health, ammo or tracker on screen, only your gun. Enemies move 1.5x faster.": "Xenomania sem HUD: sem saúde, munição ou rastreador na tela, só a sua arma. Os inimigos se movem 1,5 vez mais rápido.",
    "Normal game": "Jogo normal", "Randomised": "Aleatório", "The campaign as the original made it.": "A campanha como o original fez.",
    "Shuffle the enemies, items and level order. Choose what gets shuffled, and the seed, on the next page.": "Embaralha os inimigos, os itens e a ordem dos níveis. Escolha o que é embaralhado, e a semente, na próxima página.",
    "Randomiser": "Aleatório",
    "Enemies: Shuffled": "Inimigos: Embaralhados",
    "Enemies: Original": "Inimigos: Originais",
    "Items: Shuffled": "Itens: Embaralhados",
    "Items: Original": "Itens: Originais",
    "Level order: Shuffled": "Ordem dos níveis: Embaralhada",
    "Level order: Original": "Ordem dos níveis: Original",
    "Starting weapons: All four": "Armas iniciais: Todas as quatro",
    "Starting weapons: Original": "Armas iniciais: Originais",
    "Praetorian mini-boss: On": "Minichefe Pretoriana: Sim",
    "Praetorian mini-boss: Off": "Minichefe Pretoriana: Não",
    "Elite squads: Off": "Esquadrões de elite: Não",
    "Elite squads: Some": "Esquadrões de elite: Alguns",
    "Elite squads: Many": "Esquadrões de elite: Muitos",
    "Skip": "Pular",
    "Enter or click: Skip": "Enter ou clique: Pular",
    "Character: Alien Handler": "Personagem: Adestrador de Aliens",
    "Character: Soldier": "Personagem: Soldado",
    "Character: Crew": "Personagem: Tripulação",
    "Enemy speed: Original": "Velocidade dos inimigos: Original",
    "Enemy speed: Fast": "Velocidade dos inimigos: Rápida",
    "Enemy speed: Slow": "Velocidade dos inimigos: Lenta",
    "Enemy speed: Mixed": "Velocidade dos inimigos: Mista",
    "How fast enemies move. Slow: three quarters of their usual speed. Fast: half as fast again. Mixed: each enemy gets its own speed, from slow to fast. Original: as the level made them. Their attacks are unchanged.": "A velocidade com que os inimigos se movem. Lenta: três quartos da velocidade habitual. Rápida: uma vez e meia mais rápidos. Mista: cada inimigo tem a sua própria velocidade, de lenta a rápida. Original: como a fase os fez. Os ataques não mudam.",
    "Off: no elites. Some or Many: each level rolls a chance (Some 5%, Many 15%) that a pair of black-clad alien handlers comes hunting you once, at a random time, arriving out of sight. The next level rolls again. Elites run as fast as the aliens, never stop hunting, take far more punishment, fire four times as often (rounds that take 3 health, and a good chance any shot is a pulse rifle grenade), and drop ammunition for the gun you're shortest on. They don't count towards kills.": "Não: sem elite. Alguns ou Muitos: cada nível sorteia uma chance (Alguns 5%, Muitos 15%) de que um par de adestradores de aliens vestidos de preto venha caçar você uma vez, num momento aleatório, surgindo fora de vista. O nível seguinte sorteia de novo. As elites correm tão rápido quanto os aliens, nunca param de caçar você, aguentam muito mais, atiram quatro vezes mais (balas que tiram 3 de vida, e muitos tiros são granadas de rifle de pulso) e deixam munição para a arma que mais precisa. Não contam como abates.",
    "On: each level with room for her gets a Praetorian, the Queen's black-skinned guardian, in place of one of its enemies (two in the biggest levels). Big and fast, but far easier to kill than the Queen. Never in the Queen's own lairs. Off: no Praetorians.": "Sim: cada nível com espaço para ela recebe uma Pretoriana, a guardiã negra da Rainha, no lugar de um dos seus inimigos (duas nos maiores níveis). Grande e rápida, mas muito mais fácil de matar que a Rainha. Nunca nos covis da Rainha. Não: sem Pretorianas.",
    "Praetorian": "Pretoriana",
    "Seed: Random": "Semente: Aleatória",
    "Seed": "Semente",
    "Start game": "Começar jogo",
    "Enemies: Aliens only": "Inimigos: Só alienígenas",
    "Enemies: Humanoids only": "Inimigos: Só humanoides",
    "Enemies: Facehuggers only": "Inimigos: Só facehuggers",
    "Shuffled: each enemy becomes a random kind, alien or human. Aliens only or Humanoids only: every one becomes an alien, or a guard, soldier, synthetic or handler. Facehuggers only: every one becomes a facehugger, and every crate hides one more. No Queens in normal levels, and missions change to match. Original: as the original put them.": "Embaralhados: cada inimigo vira um tipo aleatório, alienígena ou humano. Só alienígenas ou Só humanoides: todos viram alienígenas, ou guardas, soldados, sintéticos ou adestradores. Só facehuggers: todos viram facehuggers, e cada caixa esconde mais um. Sem Rainhas nos níveis normais, e as missões se ajustam. Originais: como o original os colocou.",
    "Shuffled: weapons, ammunition, health, armour and equipment swap places. ID tags only go where you can always reach them, and batteries never move. Original: items stay put.": "Embaralhados: armas, munição, saúde, armadura e equipamento trocam de lugar. As placas de identificação só vão para onde você sempre pode alcançá-las, e as baterias nunca saem do lugar. Originais: os itens ficam onde estão.",
    "Shuffled: levels come in a random order inside their own section (Colony, Prison, Bone Ship). Boss levels and bonus stages stay where they are. Original: the usual order.": "Embaralhada: os níveis vêm em ordem aleatória dentro da própria seção (Colônia, Prisão, Nave de ossos). Níveis de chefe e fases bônus ficam no lugar. Original: a ordem de sempre.",
    "All four: the shotgun, pulse rifle, flamethrower and smartgun are all in the first level you play. Original: weapons turn up where the level puts them.": "Todas as quatro: a escopeta, o rifle de pulso, o lança-chamas e a smartgun estão todos no primeiro nível que você joga. Originais: as armas aparecem onde o nível as coloca.",
    "Random: every game gets a new layout. Press Enter to type a seed, so you can play a layout again or share it; the same seed and settings give the same game. Left or Right sets it back to Random.": "Aleatória: cada jogo tem uma disposição nova. Aperte Enter para digitar uma semente, para jogar de novo ou compartilhar uma disposição; a mesma semente e os mesmos ajustes dão o mesmo jogo. Esquerda ou Direita volta para Aleatória.",
    "Begin the Randomised campaign with these settings.": "Começa a campanha aleatória com estes ajustes.",
    "Continue": "Continuar", "Continue from mission": "Continuar da missão", "with your saved equipment.": "com seu equipamento salvo.",
    "Return to your current game.": "Voltar ao jogo atual.", "Resume Game": "Retomar", "Start": "Começar",
    "Choose a difficulty and begin the solo campaign.": "Escolha uma dificuldade e comece a campanha solo.", "Extermination": "Extermínio",
    "Hunt Xenomorphs with a squad of Alien Handlers across three Colony missions.": "Cace xenomorfos com um esquadrão de adestradores em três missões da colônia.",
    "Survival": "Sobrevivência", "Fight waves in Classic Survival or face five Queens in Queen's Revenge!": "Enfrente ondas na Sobrevivência clássica ou cinco Rainhas em «A vingança da Rainha!».",
    "Custom Maps": "Mapas personalizados", "Custom map support is planned for a future update.": "Os mapas personalizados chegarão numa atualização futura.",
    "Online Co-Op": "Cooperativo online", "Online Co-op": "Cooperativo online",
    "Host or join the full campaign or either Survival mode with a friend.": "Jogue a campanha ou um modo Sobrevivência com um amigo, como anfitrião ou convidado.",
    "Load": "Carregar", "Choose an end-of-mission save and restore your equipment and progress.": "Escolha um jogo salvo no fim de uma missão e recupere equipamento e progresso.",
    "Options": "Opções", "Adjust graphics, display, audio, and controls.": "Gráficos, tela, som e controles.",
    "Play Game": "Jogar", "Start, load or continue the campaign, Survival, Extermination or online co-op.": "Comece, carregue ou continue a campanha, a Sobrevivência, o Extermínio ou o cooperativo online.",
    "Enter Password": "Senha", "Enter an original level password or cheat code.": "Digite uma senha do jogo original ou um código de trapaça.",
    "Stats": "Estatísticas", "Review campaign progress, Survival records, and achievements.": "Progresso, recordes de Sobrevivência e conquistas.",
    "Replays": "Replays", "Watch recorded gameplay and open its screenshots.": "Assista a partidas gravadas e às capturas de tela delas.",
    "Exit": "Sair", "Close Alien Trilogy and return to Windows.": "Fechar o Alien Trilogy e voltar ao Windows.",
    "F1: Options": "F1: Opções", "Arrow keys: select/change   Enter: confirm   Esc: back": "Setas: escolher/mudar   Enter: confirmar   Esc: voltar",
    "Victory": "Vitória", "Campaign missions cleared": "Missões concluídas", "Perfect": "Perfeito", "Survival runs": "Partidas de Sobrevivência", "Wins": "Vitórias",
    "Survival kills": "Abates na Sobrevivência", "Deaths": "Mortes", "Ammo used": "Munição usada", "Minutes played": "Minutos jogados", "Best score": "Melhor pontuação",
    "Best waves": "Mais ondas", "Achievements": "Conquistas", "Points": "Pontos", "Saved replays": "Replays salvos",
    "Continue Extermination - Level": "Continuar extermínio - nível", "3: Queen's Lair": "3: Covil da Rainha", "Play Extermination": "Jogar extermínio",
    "Load Extermination": "Carregar extermínio", "Back": "Voltar", "Continue Extermination": "Continuar extermínio",
    "Clear three Colony decks, recover crew ID tags and defeat the Queen.": "Limpe três conveses da colônia, recupere as placas da tripulação e mate a Rainha.",
    "Pick up from the Extermination level you reached (its own save, apart from the story and co-op).": "Continue do nível de extermínio alcançado (jogo salvo à parte da história e do cooperativo).",
    "Play the Extermination level saved in this slot.": "Jogar o nível de extermínio deste espaço.",
    "Save this Extermination level to this slot (you restart it from its beginning).": "Salvar este nível aqui (ele recomeça do início).",
    "Save this Extermination level to one of Extermination's own slots.": "Salvar este nível num espaço do extermínio.",
    "Load a level from Extermination's own save slots.": "Carregar um nível dos espaços do extermínio.",
    "Play an Extermination level from one of its three save slots.": "Jogar um nível de um dos três espaços.",
    "Extermination level": "Nível de extermínio", "saved to slot": "salvo no espaço",
    "Watch Replay": "Ver replay", "Screenshots": "Capturas", "Older Replay": "Replay anterior", "Newer Replay": "Replay seguinte",
    "Unlocked Achievements": "Conquistas desbloqueadas", "All Achievements": "Todas as conquistas", "Survival Run History": "Histórico de Sobrevivência",
    "Previous achievement": "Conquista anterior", "Next achievement": "Próxima conquista", "No recorded gameplay yet.": "Ainda não há partidas gravadas.",
    "No achievements unlocked yet.": "Ainda não há conquistas.", "points": "pontos", "Unlocked": "Desbloqueada", "Locked": "Bloqueada", "/101 unlocked": "/101 desbloqueadas",
    "No Survival runs recorded.": "Ainda não há partidas de Sobrevivência.", "Run History": "Histórico", "Previous run": "Partida anterior", "Next run": "Próxima partida",
    "Main menu": "Menu principal", "Play the selected recorded mission or Survival run.": "Reproduzir a gravação escolhida.",
    "Open the screenshot folder for this replay.": "Abrir a pasta de capturas deste replay.", "Select an older recording.": "Gravação anterior.",
    "Select a more recent recording.": "Gravação seguinte.", "Browse the achievements you have earned.": "Ver suas conquistas.",
    "Browse the full achievement list and its requirements.": "Ver todas as conquistas e seus requisitos.",
    "Review kills, accuracy, waves, and score for each recorded run.": "Abates, precisão, ondas e pontos de cada partida.",
    "View the previous achievement in this list.": "Conquista anterior da lista.", "View the next achievement in this list.": "Próxima conquista da lista.",
    "View an older Survival run.": "Partida de Sobrevivência anterior.", "View a more recent Survival run.": "Partida de Sobrevivência seguinte.",
    "No screenshots for this replay yet.": "Ainda não há capturas deste replay.", "Could not open the screenshots folder.": "Não foi possível abrir a pasta de capturas.",
    "Replay data could not be played.": "Não foi possível reproduzir o replay.", "Replay recording stopped": "Gravação parada",
    "Arena": "Arena", "Xeno Skulls": "Caveiras xeno", "Play Classic Survival": "Sobrevivência clássica", "Play Queen's Revenge!": "A vingança da Rainha!",
    "Scoring Skulls": "Caveiras de pontuação", "Fun Skulls": "Caveiras de diversão", "ON": "SIM", "OFF": "NÃO", "No score": "Sem pontos",
    "Survive ten waves and defeat the final Queen in the selected arena.": "Sobreviva a dez ondas e mate a Rainha final na arena escolhida.",
    "Cycle between Colony Hive, Foundry Lair, and Derelict Lair.": "Colmeia da colônia, Covil da fundição ou Covil da nave abandonada.",
    "Start with all five weapons and defeat five Queens in one wave.": "Comece com as cinco armas e mate cinco Rainhas numa só onda.",
    "Choose modifiers for your next Survival run.": "Modificadores para a próxima partida.", "Increase the challenge for a higher final score.": "Mais desafio para mais pontos.",
    "Change the rules for fun and disable scoring for the run.": "Mude as regras por diversão; a partida não pontua.",
    "Enabling any Fun Skull makes the run unscored.": "Com uma caveira de diversão, a partida não pontua.",
    "Arena map unavailable": "Mapa da arena indisponível", "White: start\nAmber: elevators": "Branco: início\nÂmbar: elevadores",
    "Missing arena files for": "Faltam arquivos da arena:", "Classic Survival": "Sobrevivência clássica", "Queen's Revenge!": "A vingança da Rainha!", "Campaign": "Campanha",
    "Host game": "Criar partida", "Host IP": "IP do anfitrião", "Paste invitation code": "Colar código de convite", "Invitation code: pasted": "Código de convite: colado",
    "Join game": "Entrar", "Difficulty": "Dificuldade", "TCP port": "Porta TCP", "Mode": "Modo", "Mode: Campaign": "Modo: campanha",
    "Mode: Classic Survival": "Modo: sobrevivência clássica", "Mode: Queen's Revenge!": "Modo: a vingança da Rainha!", "Start session": "Iniciar sessão",
    "Copy invitation code": "Copiar código de convite", "Leave lobby": "Sair da sala", "Ready - waiting": "Pronto - aguardando", "Ready": "Pronto",
    "Scores": "Pontos", "Exit to main menu": "Menu principal", "Return to co-op lobby": "Voltar à sala", "Disconnect": "Desconectar", "TEAM SCORE": "PONTOS DA EQUIPE",
    "Open a lobby using the selected mode and arena.": "Abrir uma sala com o modo e a arena escolhidos.", "Choose the campaign or a Survival mode.": "A campanha ou um modo Sobrevivência.",
    "Enter the host's IP address before joining.": "Digite o IP do anfitrião antes de entrar.",
    "Connect using the host's address, TCP port, and invitation code.": "Conectar com o endereço, a porta TCP e o código do anfitrião.",
    "Set the connection port. Both players must use the same port.": "Porta de conexão. Os dois jogadores devem usar a mesma.",
    "Start the selected mode once your teammate is ready.": "Iniciar o modo quando seu parceiro estiver pronto.",
    "Copy the session invitation to share with your teammate.": "Copiar o convite para seu parceiro.",
    "Close your connection and return to the main menu.": "Fechar a conexão e voltar ao menu.",
    "You are ready. The host can start the campaign.": "Você está pronto. O anfitrião pode começar.", "Tell the host you are ready to play.": "Avisar o anfitrião que você está pronto.",
    "View the team's points, kills, and deaths.": "Pontos, abates e mortes da equipe.", "Return to the lobby with your teammate after the campaign.": "Voltar à sala depois da campanha.",
    "Leave the co-op session and return to the main menu.": "Sair do cooperativo e voltar ao menu.",
    "The host advances after a pass or retries a failed mission.": "O anfitrião avança após vencer a missão ou a repete se falhar.",
    "Paste the invitation code shared by the host.": "Cole o código do anfitrião.", "Set the difficulty for the next hosted campaign.": "Dificuldade da próxima campanha que você criar.",
    "Type the host IPv4 address. Enter to finish.": "Digite o IPv4 do anfitrião. Enter para terminar.", "Type TCP port (1-65535). Enter to finish.": "Digite a porta TCP (1-65535). Enter para terminar.",
    "Unavailable during co-op": "Indisponível no cooperativo", "Cheats unavailable in co-op": "Trapaças indisponíveis no cooperativo",
    "Cheats are disabled during online co-op.": "As trapaças ficam desativadas no cooperativo.",
    "9mm Pistol": "Pistola 9 mm", "Shotgun": "Escopeta", "Flamethrower": "Lança-chamas", "Pulse Rifle": "Rifle de pulso", "Smart Gun": "Smartgun", "Smartgun": "Smartgun",
    "Pulse rifle": "Rifle de pulso", "Pistol": "Pistola", "9mm automatic": "Automática 9 mm", "Batteries": "Baterias", "Mission": "Missão", "Save Game": "Salvar",
    "Load Game": "Carregar", "Exit Game": "Sair do jogo", "Selected": "Equipada", "Available": "Disponível", "Not available": "Indisponível", "Ammunition": "Munição",
    "Clips": "Pentes", "Inspect this weapon and equip it if you own it.": "Examinar a arma e equipá-la se você a tiver.",
    "Check available batteries and use one on a nearby compatible panel.": "Ver as baterias e usar uma num painel próximo.",
    "Review mission objectives and the map.": "Rever os objetivos da missão e o mapa.",
    "End the current session and return to the title screen.": "Encerrar a partida e voltar à tela de título.", "Return to the title screen.": "Voltar à tela de título.",
    "Open the confirmation to quit Alien Trilogy.": "Sair do Alien Trilogy.", "batteries available": "baterias disponíveis", "Weapon not available": "Arma indisponível",
    "You have not collected this weapon.": "Você ainda não tem esta arma.",
    "Retry Mission": "Repetir missão", "Quit Game": "Sair do jogo", "Continue game": "Continuar", "Save game": "Salvar",
    "MISSION ASSESSMENT": "RELATÓRIO DA MISSÃO", "Aliens": "Aliens", "ENTER PASSWORD": "SENHA", "LEVEL PASSWORD": "SENHA DO NÍVEL",
    "MISSION COMPLETE": "MISSÃO CUMPRIDA", "MISSION FAILED": "MISSÃO FRACASSADA", "Required": "Necessário",
    "Continue to the mission result options.": "Ir às opções de fim de missão.", "Reveal the full mission statistics.": "Mostrar todas as estatísticas.",
    "Restart the failed mission from its entrance.": "Recomeçar a missão fracassada do início.", "Proceed to the next mission.": "Ir para a próxima missão.",
    "Choose a slot for your mission progress and equipment.": "Escolha um espaço para o progresso e o equipamento.", "Progress and carried loot saved.": "Progresso e equipamento salvos.",
    "Enter": "Confirmar", "Submit the entered level password or cheat code.": "Confirmar a senha ou a trapaça.", "CHEATS ACTIVATED": "TRAPAÇAS ATIVADAS",
    "INVALID PASSWORD": "SENHA INVÁLIDA", "Progress not saved": "Progresso não salvo", "Continue without saving": "Continuar sem salvar",
    "Your progress is not saved. Quitting before your next save loses this mission.": "Seu progresso não está salvo. Se sair antes de salvar, você perde esta missão.",
    "Player indestructible: On": "Invencível: sim", "Player indestructible: Off": "Invencível: não", "Unlimited ammunition: On": "Munição infinita: sim",
    "Unlimited ammunition: Off": "Munição infinita: não", "Gimme weapons": "Todas as armas", "Starting level": "Nível inicial", "Player indestructible": "Invencível",
    "Toggle protection from damage.": "Ativar ou não a proteção contra dano.", "Unlimited ammunition": "Munição infinita", "Toggle unlimited ammunition.": "Ativar ou não a munição infinita.",
    "Grant all weapons.": "Receber todas as armas.", "Choose which mission a new campaign starts on.": "Missão inicial de uma campanha nova.",
    "Manage the cheats unlocked by password.": "Gerenciar as trapaças desbloqueadas por senha.",
    "SFX and music": "Efeitos e música", "Controls": "Controles", "Camera Sway": "Balanço da câmera", "Graphics": "Gráficos", "Credits": "Créditos",
    "Language": "Idioma", "Cheats": "Trapaças", "Volume": "Volume", "Difficulty (Locked)": "Dificuldade (bloqueada)", "Camera Sway: Sway and bob": "Balanço da câmera: balanço e oscilação", "Camera Sway: Bob only": "Balanço da câmera: só oscilação",
    "Camera Sway: Off": "Balanço da câmera: não", "Choose the language the game is shown in. Language packs go in the languages folder.": "Idioma do jogo. Os pacotes de idioma ficam na pasta «languages».",
    "Adjust sound effects, music, and headphone audio.": "Efeitos sonoros, música e áudio para fones de ouvido.", "Set keyboard, mouse, and controller inputs.": "Teclado, mouse e controle.",
    "Choose the default difficulty for a new campaign.": "Dificuldade de uma campanha nova.", "Sway and bob tilts the camera from side to side with each step, as the original does. Bob only keeps the up and down bob. Off holds the camera still.": "Balanço e oscilação inclina a câmera de um lado para o outro a cada passo, como o original. Só oscilação mantém o sobe e desce. Não deixa a câmera parada.",
    "Set the display mode, resolution, monitor, frame rate and brightness.": "Modo de tela, resolução, monitor, quadros por segundo e brilho.", "Set rendering, the graphics API, antialiasing and texture filtering.": "Renderização, API gráfica, antialiasing e filtragem de texturas.", "Modern Enhancements": "Melhorias modernas", "Optional modern changes: field of view, crosshair, weapon switching, HD textures and more.": "Mudanças modernas opcionais: campo de visão, mira, troca de arma, texturas HD e mais.",
    "Visuals": "Visual", "HUD": "HUD", "Gameplay": "Jogabilidade", "Field of view, draw distance, the CRT filter, HD textures and level fades.": "Campo de visão, distância de visão, filtro CRT, texturas HD e transições de fase.", "Crosshair, damage flash, the HUD backing, item timers and the map.": "Mira, flash de dano, fundo do HUD, temporizadores de itens e mapa.", "Running, strafing, weapon switching, reloads, saving and how your shots fly.": "Corrida, movimento lateral, troca de arma, recarga, salvamento e como seus tiros voam.",
    "Read the credits for Alien Trilogy: Enhanced Version and the original game.": "Créditos do Alien Trilogy: Enhanced Version e do jogo original.",
    "Scroll to see the credits: Alien Trilogy: Enhanced Version, then the original game.": "Role a tela: Alien Trilogy: Enhanced Version e depois o original.",
    "Return to the main menu.": "Voltar ao menu principal.", "Return to the previous menu.": "Voltar ao menu anterior.",
    "Difficulty stays locked for the current campaign.": "Nesta campanha a dificuldade não muda.", "Difficulty is locked for this campaign.": "A dificuldade desta campanha está bloqueada.",
    "selected for the next mission": "escolhida para a próxima missão", "Select the easiest campaign difficulty.": "A dificuldade mais fácil.",
    "Select the standard campaign difficulty.": "A dificuldade normal.", "Select the hardest campaign difficulty.": "A dificuldade mais difícil.",
    "Save anywhere: On": "Salvar em qualquer lugar: sim", "Save anywhere: Off": "Salvar em qualquer lugar: não", "Save anywhere": "Salvar em qualquer lugar",
    "Save and load the campaign at any moment from the pause menu (F5 saves, F8 loads). Off keeps the original saving.":
        "Salve e carregue a campanha quando quiser pelo menu de pausa (F5 salva, F8 carrega). «Não» mantém o salvamento original.",
    "Save State": "Salvar estado", "Load State": "Carregar estado", "Save the game exactly as it is now.": "Salvar o jogo exatamente como está.",
    "Return to a moment you saved.": "Voltar a um momento salvo.", "Save the game exactly as it is now to this slot.": "Salvar o jogo exatamente como está neste espaço.",
    "Return to the moment saved in this slot.": "Voltar ao momento deste espaço.", "Save anywhere is off (Options)": "Salvar em qualquer lugar está desativado (Opções)",
    "Save states are for the solo campaign only": "Só na campanha solo", "Cannot save now": "Não é possível salvar agora", "Cannot save while dead": "Não é possível salvar morto",
    "Cannot save with a facehugger attached": "Não é possível salvar com um facehugger no rosto", "This slot has no save state": "Este espaço está vazio",
    "This save state is from another version of the game": "Este jogo salvo é de outra versão do jogo", "This save state is damaged": "Este jogo salvo está danificado",
    "This file is not a save state": "Este arquivo não é um jogo salvo", "The saved mission is not installed": "A missão salva não está instalada",
    "This save state is from a different map": "Este jogo salvo é de outro mapa",
    "Fire": "Atirar", "Grenade / secondary fire": "Granada / tiro secundário", "Use": "Usar", "Next weapon": "Próxima arma", "Previous weapon": "Arma anterior",
    "Sprint": "Correr", "Objectives": "Objetivos", "Auto mapper": "Automapa", "Auto Mapper": "Automapa", "Pause": "Pausa", "Forward": "Avançar", "Backward": "Recuar",
    "Strafe left": "Passo à esquerda", "Strafe right": "Passo à direita", "Restart": "Reiniciar", "Left mouse": "Botão esquerdo", "Right mouse": "Botão direito",
    "Middle mouse": "Botão do meio", "Mouse sensitivity": "Sensibilidade do mouse", "Invert mouse: On": "Inverter mouse: sim", "Invert mouse: Off": "Inverter mouse: não",
    "Invert mouse": "Inverter mouse", "Restore defaults": "Restaurar padrão", "Controller settings": "Ajustes do controle",
    "Choose a new keyboard or mouse input for this action.": "Escolha uma tecla ou botão do mouse para esta ação.", "Press a key or mouse button. Esc cancels.": "Aperte uma tecla ou botão. Esc cancela.",
    "Adjust how fast the camera turns when you move the mouse. Go below 1.0 for high-DPI mice.": "Velocidade de giro da câmera com o mouse. Use menos de 1.0 para mouses de DPI alto.", "Reverse vertical mouse look.": "Inverter o eixo vertical do mouse.",
    "Reset the controls to their default settings.": "Restaurar os controles.", "Adjust controller aim, vibration, and button bindings.": "Mira, vibração e botões do controle.",
    "Controller: On": "Controle: sim", "Controller: Off": "Controle: não", "Horizontal sensitivity": "Sensibilidade horizontal", "Vertical sensitivity": "Sensibilidade vertical",
    "Invert look: On": "Inverter visão: sim", "Invert look: Off": "Inverter visão: não", "Stick deadzone": "Zona morta do analógico", "Vibration": "Vibração", "Vibration: Off": "Vibração: não",
    "Remap buttons": "Mapear botões", "Test vibration": "Testar vibração", "Restore controller defaults": "Restaurar o controle", "Restore default layout": "Restaurar botões",
    "No controller connected": "Nenhum controle", "Controller": "Controle", "Enable or disable controller input.": "Ativar ou não o controle.",
    "Adjust how fast the right stick turns the camera.": "Velocidade de giro com o analógico direito.", "Adjust how fast the right stick looks up and down.": "Velocidade vertical com o analógico direito.",
    "Invert look": "Inverter visão", "Reverse vertical camera movement on the right stick.": "Inverter o eixo vertical do analógico direito.",
    "Set how far a stick must move before it responds.": "Quanto o analógico precisa mover antes de responder.", "Adjust controller rumble strength.": "Força da vibração.",
    "Choose a controller input for each action.": "Um botão para cada ação.", "Play a short rumble on the connected controller.": "Vibração curta do controle.",
    "Reset controller settings and bindings.": "Restaurar ajustes e botões do controle.", "Reset controller bindings to the default layout.": "Restaurar os botões.",
    "Assign a different controller input to this action.": "Atribuir outro botão a esta ação.", "Shows the currently detected controller.": "Controle detectado.",
    "Testing vibration": "Testando vibração", "Vibration is off": "A vibração está desativada", "Press a button/trigger.": "Aperte um botão ou gatilho.",
    "or Esc cancels.": "ou Esc para cancelar.", "Default layout restored": "Botões restaurados", "Navigate": "Navegar", "Choose": "Escolher", "Assign": "Atribuir",
    "Button assigned": "Botão atribuído", "Select": "Escolher", "Confirm": "Confirmar", "Use / select": "Usar / escolher", "Resume": "Retomar",
    "Controller disconnected": "Controle desconectado", "Vibration is unavailable on this controller connection": "Vibração indisponível nesta conexão",
    "Hit vibration: Off": "Vibração ao levar dano: não", "Hit vibration: Light": "Vibração ao levar dano: leve", "Hit vibration: Strong": "Vibração ao levar dano: forte",
    "Hit vibration": "Vibração ao levar dano", "Rumble when you are hurt: Strong follows the damage, Light is a fixed short pulse.": "Vibração ao levar dano: «forte» acompanha o dano, «leve» é um pulso curto.",
    "Left stick": "Analógico esquerdo", "Right stick": "Analógico direito", "D-pad up": "Direcional cima", "D-pad down": "Direcional baixo", "D-pad left": "Direcional esquerda", "D-pad right": "Direcional direita",
    "Sound Effects": "Efeitos sonoros", "Disc Music": "Música do CD", "Spatial audio: Headphones": "Áudio espacial: fones", "Spatial audio: Stereo": "Áudio espacial: estéreo",
    "Spatial audio": "Áudio espacial", "Adjust the volume of effects, weapons, and menu sounds.": "Volume de efeitos, armas e menus.",
    "Adjust the volume of the original soundtrack.": "Volume da trilha sonora original.", "Switch between headphone spatial audio and stereo.": "Áudio espacial para fones ou estéreo.",
    "Audio device could not start": "Não foi possível iniciar o dispositivo de áudio",
    "Display: Windowed": "Tela: janela", "Display: Borderless fullscreen": "Tela: cheia sem bordas", "Display: Fullscreen": "Tela: cheia",
    "Resolution": "Resolução", "Rendering: Full resolution": "Renderização: resolução total", "Rendering: Performance": "Renderização: desempenho", "Graphics API": "API gráfica",
    "Software": "Software", "Field of view": "Campo de visão", "degrees": "graus", "Aspect ratio": "Proporção", "Frame rate": "Quadros por segundo",
    "Frame rate: Unlimited": "Quadros por segundo: sem limite", "Vertical sync: On": "Sincronização vertical: sim", "Vertical sync: Off": "Sincronização vertical: não",
    "Antialiasing: Off (GPU only)": "Antialiasing: não (só GPU)", "Antialiasing": "Antialiasing", "Antialiasing: Off": "Antialiasing: não", "Monitor": "Monitor",
    "Primary display": "Monitor principal", "Texture filtering: Nearest (software)": "Filtragem: nenhuma (software)", "Texture filtering: Bilinear": "Filtragem: bilinear",
    "Texture filtering: Nearest (original)": "Filtragem: nenhuma (original)", "Performance display: On (F10)": "Indicador de desempenho: sim (F10)",
    "Performance display: Off (F10)": "Indicador de desempenho: não (F10)", "Crosshair: Off": "Mira: não", "Crosshair: Static": "Mira: fixa",
    "HD textures: On": "Texturas HD: sim", "HD textures: Off": "Texturas HD: não", "HD textures": "Texturas HD", "HD Texture Pack": "Pacote de texturas HD",
    "Use ElectronicRave's HD texture pack, placed in the textures folder. Needs a GPU renderer. Off keeps the original textures.": "Usa o pacote de texturas HD do ElectronicRave, na pasta «textures». Precisa de renderização por GPU. «Não» mantém as texturas originais.",
    "HD textures require DirectX 11, DirectX 12 or Vulkan": "As texturas HD precisam de DirectX 11, DirectX 12 ou Vulkan",
    "Free look: On": "Visão livre: sim", "Free look: Off": "Visão livre: não", "Free look": "Visão livre", "Look (hold)": "Olhar (segurar)",
    "Look up and down with the mouse or right stick. Off is the original: hold Look (hold) and use Forward/Back.": "Olhe para cima e para baixo com o mouse ou o analógico direito. «Não» é o original: segure «Olhar» e use Avançar/Recuar.",
    "CRT filter: Off": "Filtro CRT: não",
    "CRT filter: Game": "Filtro CRT: jogo",
    "CRT filter: Map": "Filtro CRT: mapa",
    "CRT filter: Both": "Filtro CRT: ambos",
    "CRT filter": "Filtro CRT",
    "Scanlines and a tube's soft edges over the game, the Auto Mapper or both, like an old TV.": "Linhas de varredura e as bordas suaves de um tubo sobre o jogo, o mapa ou ambos, como uma TV antiga.",
    "Draw distance: Original": "Distância de visão: original",
    "Draw distance: Far": "Distância de visão: longe",
    "Draw distance: Farther": "Distância de visão: mais longe",
    "Draw distance: Farthest": "Distância de visão: máxima",
    "Draw distance": "Distância de visão",
    "How far the levels stay lit before fading to black. Original is the original game's short fade.": "Até onde os níveis ficam iluminados antes de escurecer. «Original» é o escurecimento curto do jogo original.",
    "Always run: On": "Correr sempre: sim",
    "Always run: Off": "Correr sempre: não",
    "Always run": "Correr sempre",
    "Run without holding Sprint. Holding Sprint then walks instead.": "Corra sem segurar «Correr». Segurá-lo faz andar.",
    "Enemy flinching: Original": "Recuo dos inimigos: original",
    "Enemy flinching: Reduced": "Recuo dos inimigos: reduzido",
    "Enemy flinching": "Recuo dos inimigos",
    "Reduced: enemies flinch on one hit in four instead of every hit, so steady fire can't keep them stunned. Damage is unchanged.": "«Reduzido»: os inimigos recuam em um de cada quatro acertos em vez de todos, então o fogo contínuo não os paralisa. O dano não muda.",
    "Mouse 4": "Botão 4",
    "Mouse 5": "Botão 5",
    "Wheel up": "Roda para cima",
    "Wheel down": "Roda para baixo",
    "Restart Mission": "Reiniciar missão",
    "Start this mission again from its entrance, with the equipment you brought into it.": "Recomece esta missão do início, com o equipamento que você tinha ao entrar.",
    "Scroll the briefing with Up/Down or the mouse wheel.": "Role o briefing com Cima/Baixo ou a roda do mouse.",
    "Record replays: On": "Gravar replays: sim",
    "Record replays: Off": "Gravar replays: não",
    "Record replays": "Gravar replays",
    "Delete Replay": "Apagar replay",
    "Delete All Replays": "Apagar todos os replays",
    "Record each mission and Survival run to watch later from this page. Off saves disk space.": "Grava cada missão e partida de Sobrevivência para assistir nesta página. «Não» economiza espaço em disco.",
    "Delete this replay for good. Its screenshots are kept.": "Apaga este replay para sempre. As capturas são mantidas.",
    "Keep this replay.": "Manter este replay.",
    "Delete every replay for good. Screenshots are kept.": "Apaga todos os replays para sempre. As capturas são mantidas.",
    "Keep your replays.": "Manter seus replays.",
    "Replay deleted": "Replay apagado",
    "All replays deleted": "Todos os replays apagados",
    "The replay could not be deleted": "Não foi possível apagar o replay",
    "Weapon switch: Original": "Troca de arma: original",
    "Weapon switch: Fast": "Troca de arma: rápida",
    "Weapon switch": "Troca de arma",
    "Level fades: On": "Transições de nível: sim",
    "Level fades: Off": "Transições de nível: não",
    "Level fades": "Transições de nível",
    "Bullet range: Original": "Alcance dos tiros: original",
    "Bullet range: Match draw distance": "Alcance dos tiros: igual à distância de visão",
    "Original: your shots stop hitting at the original fade distance. Match draw distance: they reach as far as you can see. Off in online co-op.": "Original: seus tiros param de acertar na distância de escurecimento original. Igual à distância de visão: chegam até onde você enxerga. Desativado no cooperativo online.",
    "Reload: Original": "Recarga: original",
    "Reload: Keep rounds": "Recarga: manter balas",
    "Original: reloading early throws away the rounds left in the clip. Keep rounds: they stay, and the clip is topped up.": "Original: recarregar antes da hora joga fora as balas que restam no pente. Manter balas: elas ficam e o pente é completado.",
    "Original lowers the gun out of view and raises the next one, as the original. Fast swaps at once.": "«Original» abaixa a arma para fora da vista e levanta a próxima, como o original. «Rápida» troca na hora.",
    "Fade in as a level starts, and turn round in the lift as it fades out at the exit. Off loads at once.": "Transição ao começar um nível, e ao escurecer na saída. «Não» carrega na hora.",
    "Brightness": "Brilho", "# (original)": "# (original)", "# (hidden)": "# (oculto)",
    "Contrast": "Contraste",
    "Gamma": "Gama",
    "Highlights": "Realces",
    "Midtones": "Meios-tons",
    "Shadows": "Sombras",
    "Rocket Man: On": "Rocket Man: sim", "Rocket Man: Off": "Rocket Man: não", "Chipmunk mode: On": "Modo esquilo: sim", "Chipmunk mode: Off": "Modo esquilo: não", "Exploding corpses: On": "Cadáveres explosivos: sim", "Exploding corpses: Off": "Cadáveres explosivos: não", "Rocket Man": "Rocket Man", "Chipmunk mode": "Modo esquilo", "Exploding corpses": "Cadáveres explosivos", "Every gun fires grenades, using its own ammunition.": "Todas as armas disparam granadas com a própria munição.", "Sound effects and voices play fast and squeaky.": "Os efeitos e as vozes ficam rápidos e finos.", "Enemies blow up when they die. Stand well back.": "Os inimigos explodem ao morrer. Fique bem longe.",
    "Recoil overdrive: On": "Coice extremo: sim", "Recoil overdrive: Off": "Coice extremo: não", "Recoil overdrive": "Coice extremo", "Knockback party: On": "Festa dos empurrões: sim", "Knockback party: Off": "Festa dos empurrões: não", "Knockback party": "Festa dos empurrões", "Every shot shoves you backwards. The shotgun sends you flying.": "Cada tiro empurra você para trás. A escopeta faz você voar.", "Anything you hit goes flying. Try it with Recoil overdrive.": "Tudo o que você acerta sai voando. Experimente com Coice extremo.",
    "No clipping: On": "Atravessar paredes: sim", "No clipping: Off": "Atravessar paredes: não", "No clipping": "Atravessar paredes", "Walk through walls and closed doors.": "Atravesse paredes e portas fechadas.",
    "HUD opacity": "Opacidade do HUD",
    "OK": "OK",
    "Stretch or soften the difference between dark and light. 0 is the original.": "Acentua ou suaviza a diferença entre escuro e claro. 0 é o original.",
    "Lift or deepen the middle of the range without touching black and white. 0 is the original.": "Clareia ou escurece o meio da escala sem mexer no preto e no branco. 0 é o original.",
    "Brighten or dim the lightest parts. 0 is the original.": "Clareia ou atenua as partes mais claras. 0 é o original.",
    "Brighten or dim the middle shades. 0 is the original.": "Clareia ou atenua os meios-tons. 0 é o original.",
    "Lift or deepen the darkest parts. 0 is the original.": "Clareia ou escurece as partes mais escuras. 0 é o original.",
    "Make the health, ammunition and tracker displays see-through, so the game shows behind them. Helps against OLED burn-in. 100% is the original.": "Deixa a saúde, a munição e o rastreador transparentes, para ver o jogo por trás. Ajuda contra marcas em telas OLED. 100% é o original.",
    "Keep these settings and return to Display.": "Mantém estes ajustes e volta para Tela.",
    "Brightness, contrast, gamma, highlights, midtones and shadows, with the game shown live as you change them.": "Brilho, contraste, gama, realces, meios-tons e sombras, com o jogo visível ao vivo enquanto você muda.",
    "Make the levels lighter or darker. 5 is the original; the HUD stays as it is.": "Clareia ou escurece os níveis. 5 é o original; o HUD não muda.",
    "Reload": "Recarregar",
    "Crosshair: Reactive": "Mira: dinâmica", "Crosshair": "Mira", "Damage flash: On": "Clarão de dano: sim", "Damage flash: Off": "Clarão de dano: não",
    "Damage flash": "Clarão de dano", "Flash the edges of the screen red when you are hurt. Off keeps the original look.": "As bordas da tela ficam vermelhas ao levar dano. «Não» mantém o visual original.",
    "Display": "Tela", "Switch between windowed, borderless fullscreen, and fullscreen.": "Janela, tela cheia sem bordas ou tela cheia.",
    "Choose the game's display resolution.": "Resolução do jogo.", "Rendering": "Renderização",
    "Choose full-resolution rendering or reduce rendering cost in Performance mode.": "Resolução total, ou renderização leve no modo desempenho.",
    "Choose a renderer. Restart the game to apply the change.": "Escolha o renderizador. Vale ao reiniciar.",
    "Adjust how much of the world is visible. HUD size stays the same.": "Quanto do mundo aparece. O HUD não muda de tamanho.", "Choose the shape of the gameplay area.": "Formato da área de jogo.",
    "Set a maximum frame rate or allow unlimited FPS.": "Limite de quadros, ou sem limite.", "Vertical sync": "Sincronização vertical",
    "Sync presentation to the monitor to reduce tearing.": "Sincronizar com o monitor para evitar cortes na imagem.", "Smooth geometry edges with MSAA on a GPU renderer.": "Suavizar bordas com MSAA (GPU).",
    "Choose which monitor displays the game.": "Monitor do jogo.", "Texture filtering": "Filtragem de texturas",
    "Choose sharp original pixels or smoother bilinear textures.": "Pixels nítidos originais ou texturas suavizadas.", "Performance display": "Indicador de desempenho",
    "Show or hide FPS and frame time. You can also press F10.": "Mostrar os quadros por segundo. Também com F10.",
    "Reactive: a crosshair for each weapon that opens as you fire and move and turns red on a target.": "Dinâmica: uma mira para cada arma que abre ao atirar e se mover e fica vermelha sobre um alvo.",
    "Bilinear filtering requires DirectX 11, DirectX 12 or Vulkan": "A filtragem bilinear precisa de DirectX 11, DirectX 12 ou Vulkan",
    "MSAA requires DirectX 11, DirectX 12 or Vulkan": "O MSAA precisa de DirectX 11, DirectX 12 ou Vulkan", "Restart the game to apply the graphics API.": "Reinicie o jogo para mudar a API gráfica.",
    "Display mode unavailable. Using borderless fullscreen.": "Modo indisponível. Usando tela cheia sem bordas.", "Auto": "Auto",
    "No": "Não", "Yes": "Sim", "Slot": "Espaço", "- Empty": "- vazio", "- Level": "- nível", "Empty": "Vazio", "This slot is empty.": "Este espaço está vazio.",
    "No valid progress save is available.": "Não há nenhum jogo salvo válido.", "Could not save to this slot.": "Não foi possível salvar aqui.",
    "Load campaign progress and equipment from this slot.": "Carregar progresso e equipamento deste espaço.", "Save the next mission and your carried equipment to this slot.": "Salvar a próxima missão e o equipamento aqui.",
    "Replace the current mission and choose a difficulty for a new campaign.": "Abandonar a partida e escolher a dificuldade de uma campanha nova.",
    "Keep your current campaign.": "Continuar a campanha atual.", "Restart this mission from its entrance.": "Recomeçar esta missão do início.",
    "Keep playing from your current position.": "Continuar de onde você está.", "Close the game. Progress since your last save will be lost.": "Fechar o jogo. O que foi jogado desde o último salvamento será perdido.",
    "Cancel and return to the previous screen.": "Cancelar e voltar.", "Close the map and return to the game.": "Fechar o mapa e voltar ao jogo.",
    "Enter or the wheel: zoom in and out. Arrows: move the close-up, or turn the map. Escape: close the map.": "Enter ou a roda: aproximar e afastar. Setas: mover a vista aproximada ou girar o mapa. Esc: fechar o mapa.",
    "Eggs": "Ovos", "Facehuggers": "Facehuggers", "Chestbursters": "Chestbursters", "Bambi aliens": "Aliens bambi", "Warriors": "Guerreiros", "Queen": "Rainha",
    "Ceiling aliens": "Aliens do teto", "Colonists": "Colonos", "Guards": "Guardas", "Soldiers": "Soldados", "Synthetics": "Sintéticos", "Handlers": "Adestradores",
    "Explosive barrels": "Barris explosivos", "Crates": "Caixas", "Reinforced barricades": "Barricadas reforçadas", "Control panels": "Painéis de controle",
    "Doors unlocked": "Portas abertas", "Lifts activated": "Elevadores ativados", "ID tags": "Placas de identificação", "Objective type": "Tipo de objetivo",
    "Complete the mission objectives and reach the extraction point.": "Cumpra os objetivos e chegue ao ponto de extração.",
    "Mission objectives incomplete — press B": "Objetivos incompletos – aperte B", "Extraction complete": "Extração concluída",
    "Seismic charges": "Cargas sísmicas", "Battery": "Bateria", "Night vision goggles": "Óculos de visão noturna", "9mm ammunition clip": "Pente de 9 mm",
    "Shotgun cartridges": "Cartuchos de escopeta", "Pulse rifle clip": "Pente do rifle de pulso", "Grenades": "Granadas", "Flamethrower fuel": "Combustível do lança-chamas",
    "Flamethower fuel": "Combustível do lança-chamas", "Smartgun ammunition": "Munição da smartgun", "Identity tag": "Placa de identificação", "Hypo pack": "Kit hipodérmico",
    "Hypo Pack": "Kit hipodérmico", "Acid vest": "Colete antiácido", "Body suit": "Traje protetor", "Medikit": "Kit médico", "MediKit": "Kit médico", "DermPatch": "Adesivo dérmico",
    "Boots": "Botas", "Protective boots": "Botas protetoras", "Adrenaline": "Adrenalina", "Adreneline burst": "Descarga de adrenalina", "Shoulder lamp": "Lanterna de ombro",
    "Shoulder Lamp": "Lanterna de ombro", "Night Vision": "Visão noturna", "Item": "Item", "none": "nenhum",
    "Steam valve closed": "Válvula de vapor fechada", "Flame jet shut down": "Jato de chamas desligado", "Invalid level action": "Ação inválida",
    "Power or another switch is required": "Precisa de energia ou de outro interruptor", "Battery required": "Precisa de uma bateria", "Panel already activated": "Painel já ativado",
    "Lift requires another switch": "O elevador precisa de outro interruptor", "This level mechanism is not integrated yet": "Este mecanismo ainda não funciona",
    "No action linked to this panel": "Este painel não controla nada", "Panel activated": "Painel ativado", "Panel inactive": "Painel inativo", "Door activated": "Porta aberta",
    "Door powered up": "Porta energizada", "Door locked": "Porta trancada", "Lift activated": "Elevador ativado",
    "Activate the linked power or battery panel": "Ative o painel de energia ou bateria ligado a ela", "Shoulder lamp recharged.": "Lanterna de ombro recarregada.",
    "No shoulder lamp collected.": "Você não tem lanterna de ombro.", "Auto Mapper not collected in this level": "Você não tem o automapa neste nível", "No ammo available": "Sem munição",
    "rounds available": "balas", "No pulse rifle grenades": "Sem granadas do rifle de pulso", "No seismic charges": "Sem cargas sísmicas", "Lethal surface": "Chão mortal",
    "Molten surface damage": "Dano por metal derretido", "Corrosive surface damage": "Dano por ácido", "Restarted": "Reiniciado", "Resumed gameplay": "Partida retomada",
    "Achievement unlocked": "Conquista desbloqueada", "ALARM": "ALARME", "Enter: mission assessment": "Enter: relatório da missão", "Mission brief": "Briefing",
    "Incoming data transfer ...": "Recebendo dados ...", "Reveal briefing": "Mostrar briefing", "Hit Enter to Continue...": "Aperte Enter para continuar...", "Loading data": "Carregando dados",
    "Game Over": "Fim de jogo", "Health": "Saúde", "Armor": "Armadura", "RELOADING": "RECARREGANDO", "Live enemies": "Inimigos vivos",
    "TWO QUEENS DOWN - SUPPLIES DROPPED": "DUAS RAINHAS ABATIDAS - SUPRIMENTOS LANÇADOS", "THE QUEEN DESCENDS FROM HER THRONE.": "A RAINHA DESCE DO TRONO.",
    "THE QUEEN IS AGITATED.": "A RAINHA ESTÁ AGITADA.", "THE QUEEN IS LIVID.": "A RAINHA ESTÁ FURIOSA.", "THE QUEEN IS NOT PLEASED.": "A RAINHA NÃO ESTÁ CONTENTE.",
    "Overrun": "Dominado", "Could not save Survival run history.": "Não foi possível salvar o histórico.", "LAST LIFE": "ÚLTIMA VIDA", "QUEEN'S REVENGE!": "A VINGANÇA DA RAINHA!",
    "LEVEL CLEARED": "NÍVEL LIMPO", "ALL FIVE QUEENS DEFEATED": "AS CINCO RAINHAS CAÍRAM", "EVERY WAVE SURVIVED": "TODAS AS ONDAS SUPERADAS",
    "THE QUEEN IS DEAD": "A RAINHA ESTÁ MORTA", "(UNSCORED)": "(SEM PONTOS)", "Score": "Pontos", "Kills": "Abates", "Time": "Tempo", "Accuracy": "Precisão",
    "Once Egg Chambers is clear - every alien, every tag - its exit elevator takes the squad down to the Queen's Lair. A Smartgun waits there. Kill the Queen.":
        "Quando as Câmaras de ovos estiverem limpas – todo alien, toda placa –, o elevador de saída leva o esquadrão ao Covil da Rainha. Uma smartgun espera lá. Mate a Rainha.",
    "QUEEN'S LAIR - TAKE THE SMARTGUN AND LET RIP": "COVIL DA RAINHA - PEGUE A SMARTGUN E MANDE BALA", "CREW ARCHIVES": "ARQUIVOS DA TRIPULAÇÃO",
    "QUARANTINE LOCKERS": "ARMÁRIOS DA QUARENTENA", "RELAY CONTROL": "CONTROLE DOS RELÉS", "COOLANT MONITORING": "MONITORAMENTO DO RESFRIAMENTO", "DEPARTURE LOUNGE": "SALA DE EMBARQUE",
    "SHUTTLE SECURITY": "SEGURANÇA DA NAVETA", "RECOVER ALL ID TAGS FIRST": "PRIMEIRO RECUPERE TODAS AS PLACAS", "CLEAR THE DECK FIRST": "PRIMEIRO LIMPE O CONVÉS",
    "DEFEAT THE QUEEN BEFORE BOARDING": "MATE A RAINHA ANTES DE EMBARCAR", "CREW ID TAG RECOVERED": "PLACA RECUPERADA",
    "RECOVER THIS AREA'S ID TAGS FIRST": "PRIMEIRO RECUPERE AS PLACAS DESTA ÁREA", "CLEAR THIS AREA FIRST": "PRIMEIRO LIMPE ESTA ÁREA", "REVIVING HANDLER": "REANIMANDO O ADESTRADOR",
    "HANDLER": "ADESTRADOR", "IS BACK ON THEIR FEET": "ESTÁ DE PÉ DE NOVO", "- ACCESS GRANTED": "- ACESSO LIBERADO", "ACCESS GRANTED": "ACESSO LIBERADO",
    "THE QUEEN IS DEAD - EXTRACTION INBOUND": "A RAINHA ESTÁ MORTA - A EXTRAÇÃO ESTÁ A CAMINHO", "EXTERMINATION COMPLETE - SHUTTLE AWAY": "EXTERMÍNIO CONCLUÍDO - A NAVETA DECOLA",
    "KILL THE QUEEN": "MATE A RAINHA", "TAKE THE SMARTGUN - THEN KILL THE QUEEN": "PEGUE A SMARTGUN - DEPOIS MATE A RAINHA",
    "DECK CLEAR - THE EXIT ELEVATOR TO THE QUEEN'S LAIR": "CONVÉS LIMPO - AO ELEVADOR DO COVIL DA RAINHA", "DECK CLEAR - TO THE EXIT ELEVATOR": "CONVÉS LIMPO - AO ELEVADOR DE SAÍDA",
    "AREA TAGS RECOVERED - ON TO THE ELEVATOR": "PLACAS DA ÁREA RECUPERADAS - AO ELEVADOR", "(THIS AREA)": "(ESTA ÁREA)",
    "FACE THE ELEVATOR WALL, USE: BACK TO": "DE FRENTE PARA A PAREDE DO ELEVADOR, USAR: VOLTAR A", "USE: OPEN": "USAR: ABRIR",
    "ID TAG INSIDE: SHOOT THE CRATE OPEN": "PLACA DENTRO: ATIRE NA CAIXA", "ID TAG INSIDE: SHOOT THE LOCKER OPEN": "PLACA DENTRO: ATIRE NO ARMÁRIO",
    "USE: SEARCH BOX": "USAR: REVISTAR A CAIXA", "USE: SEARCH LOCKER": "USAR: REVISTAR O ARMÁRIO", "USE: TAKE TAG": "USAR: PEGAR A PLACA",
    "DOWN - HOLD USE TO REVIVE": "CAÍDO - SEGURE USAR PARA REANIMAR", "DEFEAT THE QUEEN": "MATE A RAINHA",
    "Photo mode": "Modo foto", "PHOTO MODE - Press H to hide guides, Enter to capture": "MODO FOTO - H esconde as guias, Enter tira a foto", "Photo saved": "Foto salva",
    "Could not save screenshot": "Não foi possível salvar a captura", "- Paused (click to capture mouse)": "- Em pausa (clique para capturar o mouse)",
    "REPLAY PAUSED   Space: resume   P: photo mode   Esc: exit": "REPLAY EM PAUSA   Espaço: continuar   P: modo foto   Esc: sair",
    "REPLAY   Space: pause   P: photo mode   Esc: exit": "REPLAY   Espaço: pausa   P: modo foto   Esc: sair",
    "Roll": "Giro", "Speed": "Velocidade", "Filter": "Filtro", "Torch": "Lanterna", "Grid": "Grade", "Off": "Não", "Thirds": "Terços", "Depth of field": "Profundidade de campo",
    "Depth of field: Off": "Profundidade de campo: não", "Focus: centre of frame": "Foco: centro", "Capture": "Foto", "Camera Speed": "Velocidade da câmera",
    "Grid: Off": "Grade: não", "Grid: Rule of Thirds": "Grade: regra dos terços", "Grid: Crosshair & Frame": "Grade: cruz e moldura", "Studio Fill Light: ON": "Luz de preenchimento: SIM",
    "Studio Fill Light: OFF": "Luz de preenchimento: NÃO", "Camera Roll Reset": "Giro da câmera restaurado", "Reset roll": "Restaurar giro", "Normal": "Normal", "Noir (B&W)": "Noir (P&B)",
    "Motion Tracker (Phosphor)": "Detector de movimento (fósforo)", "Surveillance (CCTV)": "Vigilância (câmera)", "Hive Amber": "Âmbar da colmeia", "Sepia": "Sépia",
    "Predator Tint": "Tom Predador", "Noir": "Noir", "Phosphor": "Fósforo", "CCTV": "Câmera", "Sticks Fly / Look": "Analógicos: voar / olhar", "Down / Up": "Baixo / cima",
    "WASD Fly   Space/C Up/Down   Z/X Roll   R Reset   [ ] Zoom": "WASD voar   Espaço/C cima/baixo   Z/X giro   R restaurar   [ ] zoom",
    "F Filter   G Grid   L Torch   . Step   , / DOF   Alt Mouse slider": "F filtro   G grade   L lanterna   . passo   , / profundidade   Alt controle com mouse",
    "H Hide UI   Enter Capture   Esc Exit": "H esconder   Enter foto   Esc sair",
    "Acid Skull": "Caveira do ácido", "Crippled Skull": "Caveira do aleijado", "Broken Visor Skull": "Caveira do visor quebrado", "Gun Malfunction Skull": "Caveira da arma emperrada",
    "Exoskeleton Upgrade Skull": "Caveira do exoesqueleto", "Trigger Finger Skull": "Caveira do dedo nervoso", "Electric Boots Skull": "Caveira das botas elétricas",
    "Infinite Ammo Skull": "Caveira da munição infinita", "Honey, I Shrunk The Kids Skull": "Caveira «Querida, encolhi as crianças»", "Rocket Man Skull": "Caveira do homem-foguete",
    "Last Stand Skull": "Caveira da última resistência", "No Resupply Skull": "Caveira sem suprimentos", "Swarm Skull": "Caveira do enxame",
    "Chain Reaction Skull": "Caveira da reação em cadeia", "Facehugger Party Skull": "Caveira da festa dos facehuggers", "Lucky Dip Skull": "Caveira da sorte",
    "Game Over, Man! Skull": "Caveira «Acabou, cara!»",
    "Enemy acid deals twice the damage.": "O ácido inimigo causa o dobro de dano.", "Walk and sprint 25% slower.": "Ande e corra 25% mais devagar.",
    "Hides the gameplay HUD.": "Esconde o HUD.", "Firing uses twice the normal ammo.": "Atirar gasta o dobro de munição.",
    "Xenos, the Queen, synths and humans have 25% more health.": "Xenos, a Rainha, sintéticos e humanos têm 25% mais saúde.",
    "Fire twice as fast.": "Atire duas vezes mais rápido.", "Walk and sprint twice as fast.": "Ande e corra duas vezes mais rápido.", "Infinite ammo, charges and grenades.": "Munição, cargas e granadas infinitas.",
    "Some enemies look half-size or double-size. Hitboxes stay the same.": "Alguns inimigos parecem ter metade ou o dobro do tamanho. As áreas de acerto não mudam.",
    "Every gun fires grenades using its own ammo.": "Todas as armas disparam granadas com a própria munição.", "You have one life for the entire run.": "Uma só vida para a partida inteira.",
    "Fixed caches start stocked and never refill. Enemy loot still drops.": "Os estoques começam cheios e nunca são repostos. Os inimigos continuam deixando itens.",
    "25% more Xenos per wave. The active enemy limit stays the same.": "25% mais xenos por onda. O limite de inimigos ativos não muda.",
    "Barrels and grenade kills have a 50% chance to trigger a second blast.": "Barris e granadas têm 50% de chance de causar outra explosão.",
    "Some Xenos are replaced by facehuggers each wave.": "Em cada onda alguns xenos viram facehuggers.",
    "Each wave equips a random weapon you own and gives you ammo for it.": "Cada onda equipa uma arma sua ao acaso e dá munição para ela.",
    "Enemies deal double damage. Scores 20x with Exoskeleton Upgrade.": "Os inimigos causam o dobro de dano. Pontos x20 com a caveira do exoesqueleto.",
    "Hicks would approve...": "Hicks aprovaria...", "Relight my Fire...": "Acenda meu fogo...", "10x24mm caseless action.": "10x24 mm sem estojo.", "Time for Payback!": "Hora da vingança!",
    "This thing is crap!": "Essa coisa é uma porcaria!", "Eat that!": "Toma essa!", "Let it burn!": "Deixa queimar!", "Colonial Marines' finest!": "O melhor dos Fuzileiros Coloniais!",
    "There's nothing left of 'em!": "Não sobrou nada deles!", "Nothing can phase me!": "Nada me abala!", "Tough as old boots!": "Duro na queda!",
    "I'll never get that time back...": "Esse tempo não volta mais...", "Red... or white gloop mist": "Névoa vermelha... ou branca", "Green mush everywhere!": "Gosma verde para todo lado!",
    "Well done you.": "Muito bem.", "Hold the line!": "Segurem a linha!", "Hive cleaned out.": "Colmeia limpa.", "Into the furnace.": "Para a fornalha.", "Forged in acid.": "Forjado no ácido.",
    "Nobody home...": "Não tem ninguém...", "Scrap the lot of 'em!": "Todos para o ferro-velho!", "Not a scratch.": "Nem um arranhão.", "Tour of duty.": "Missão cumprida.",
    "Skull and bones.": "Caveira e ossos.", "Last Marine standing.": "O último fuzileiro de pé.", "Better together.": "Melhor juntos.", "Bug stomper.": "Esmagador de insetos.",
    "Collect the Shotgun in Section 1 Level 1: Entrance": "Pegue a escopeta: seção 1, nível 1 (Entrada)",
    "Collect the Flamethrower in Section 1 Level 2: Outer Complex": "Pegue o lança-chamas: seção 1, nível 2 (Complexo externo)",
    "Collect the Pulse Rifle in Section 1 Level 4: Medical Lab": "Pegue o rifle de pulso: seção 1, nível 4 (Laboratório médico)",
    "Collect the Smartgun in Section 2 Level 4: Leadworks": "Pegue a smartgun: seção 2, nível 4 (Fundição de chumbo)",
    "Kill 50 enemies with the Pistol (resets upon death)": "Mate 50 inimigos com a pistola (zera ao morrer)",
    "Kill 100 enemies with the Shotgun (resets upon death)": "Mate 100 inimigos com a escopeta (zera ao morrer)",
    "Kill 75 enemies with the Flamethrower (resets upon death)": "Mate 75 inimigos com o lança-chamas (zera ao morrer)",
    "Kill 200 enemies with the Pulse Rifle (resets upon death)": "Mate 200 inimigos com o rifle de pulso (zera ao morrer)",
    "Kill 150 enemies with the Smartgun (resets upon death)": "Mate 150 inimigos com a smartgun (zera ao morrer)",
    "Reach 400 health or more": "Chegue a 400 de saúde ou mais", "Reach 200 armour": "Chegue a 200 de armadura",
    "Kill 10 Xenomorph Warriors with the Pistol (resets upon death)": "Mate 10 guerreiros xenomorfos com a pistola (zera ao morrer)",
    "Kill 15 Company Soldiers, Synthetics or Handlers with the Shotgun (resets upon death)": "Mate 15 soldados, sintéticos ou adestradores da Companhia com a escopeta (zera ao morrer)",
    "Kill 30 Facehuggers or Chestbursters with the Smartgun (resets upon death)": "Mate 30 facehuggers ou chestbursters com a smartgun (zera ao morrer)",
    "Finish off an Alien Queen using the Pistol": "Acabe com uma Rainha alien usando a pistola",
    "Survive 5 waves in the Colony Hive": "Sobreviva a 5 ondas na Colmeia da colônia", "Win the Colony Hive: all 10 waves and the Queen": "Vença na Colmeia da colônia: 10 ondas e a Rainha",
    "Survive 5 waves in the Foundry Lair": "Sobreviva a 5 ondas no Covil da fundição", "Win the Foundry Lair: all 10 waves and the Queen": "Vença no Covil da fundição: 10 ondas e a Rainha",
    "Survive 5 waves in the Derelict Lair": "Sobreviva a 5 ondas no Covil da nave abandonada", "Win the Derelict Lair: all 10 waves and the Queen": "Vença no Covil da nave abandonada: 10 ondas e a Rainha",
    "Win a Survival arena without losing a life": "Vença uma arena sem perder nenhuma vida", "Win all three Survival arenas": "Vença as três arenas",
    "Win a Survival arena with 3 or more score-multiplying skulls on": "Vença uma arena com 3 ou mais caveiras de pontuação",
    "Win a Survival arena with the Last Stand Skull on": "Vença uma arena com a caveira da última resistência",
    "Win a Survival arena in online co-op (not yet available)": "Vença uma arena no cooperativo online (ainda indisponível)", "Kill 250 enemies in one Survival run": "Mate 250 inimigos numa partida",
    "Start game": "Começar", "Load game": "Carregar", "Display credits": "Créditos", "Camera sway": "Balanço da câmera", "Enter password": "Senha",
    "Controller options": "Opções do controle", "Music volume": "Volume da música", "Sound effects volume": "Volume dos efeitos", "Video Mode": "Modo de vídeo",
    "Secrets:": "Segredos:", "Mission:": "Missão:", "Aliens:": "Aliens:", "Game Saved": "Jogo salvo", "SELECT CONTROL METHOD": "ESCOLHA OS CONTROLES",
    "EXIT GAME": "SAIR DO JOGO", "CDDA VOLUME": "VOLUME DA MÚSICA", "SFX VOLUME": "VOLUME DOS EFEITOS", "ARE YOU SURE ?": "TEM CERTEZA?", "* Loading data *": "* Carregando *",
    "Music": "Música", "SFX": "Efeitos", "Quit": "Sair", "Accept": "Aceitar", "Delete": "Apagar", "NO": "NÃO", "YES": "SIM", "None": "Nenhum",
}
COUNTED = {
    "Randomised: seed #": "Aleatório: semente #",
    "NEXT WAVE IN #": "PRÓXIMA ONDA EM #", "WAVE #/#": "ONDA #/#", "ENEMIES #": "INIMIGOS #", "LIVES #": "VIDAS #", "SCORE #": "PONTOS #",
    "# WAVES, # LIVES": "# ONDAS, # VIDAS", "# LIVES LEFT": "RESTAM # VIDAS", "XENOS LEFT #": "XENOS RESTANTES: #", "CREW ID TAGS # / #": "PLACAS DA TRIPULAÇÃO # / #",
    "Section # Level #": "Seção # nível #", "Section # - Level #": "Seção # - nível #", "Section # Supply Drop #": "Seção #, suprimentos #",
    "# batteries available": "# baterias disponíveis", "Batteries #": "Baterias #", "Kills #": "Abates #", "# Available": "# disponíveis", "Ammunition #": "Munição #",
    "Ammunition #   Clips #": "Munição #   Pentes #", "#/# unlocked": "#/# desbloqueadas", "# points": "# pontos", "Mission: #%": "Missão: #%", "Required: #%": "Necessário: #%",
    "Track #": "Faixa #", "Wave #": "Onda #", "# degrees": "# graus", "Slot #": "Espaço #", "Slot # - Empty": "Espaço # - vazio", "Slot # - Level #": "Espaço # - nível #",
    "Extermination level # saved to slot #": "Nível de extermínio # salvo no espaço #",
    "State saved to slot #": "Estado salvo no espaço #", "State loaded from slot #": "Estado carregado do espaço #",
}
TITLES = {
    "GAME TYPE": "TIPO DE JOGO",
    "OPTIONS": "OPÇÕES", "GRAPHICS": "GRÁFICOS", "VOLUME": "VOLUME", "CONTROLS": "CONTROLES", "CONTROLLER": "CONTROLE", "CONTROLLER-BINDINGS": "BOTÕES DO CONTROLE",
    "DIFFICULTY": "DIFICULDADE", "NEW-DIFFICULTY": "DIFICULDADE", "SURVIVAL": "SOBREVIVÊNCIA", "COOP": "COOPERATIVO", "COOP-LOBBY": "SALA", "COOP-PAUSE": "PAUSA",
    "COOP-SCORES": "PONTOS", "COOP-RESULTS": "RESULTADOS", "STATS": "ESTATÍSTICAS", "ACHIEVEMENTS": "CONQUISTAS", "UNLOCKED ACHIEVEMENTS": "CONQUISTAS DESBLOQUEADAS",
    "REPLAYS": "REPLAYS", "COLONY ISOLATION": "EXTERMÍNIO", "EXTERMINATION LOAD": "CARREGAR EXTERMÍNIO", "EXTERMINATION SAVE": "SALVAR EXTERMÍNIO", "LOAD": "CARREGAR",
    "SAVE": "SALVAR", "PASSWORD": "SENHA", "CONFIRM": "SAIR", "NEW-CONFIRM": "JOGO NOVO", "RESTART-CONFIRM": "REINICIAR?", "CHEATS": "TRAPAÇAS", "CREDITS": "CRÉDITOS",
    "MISSION": "MISSÃO", "MAP": "MAPA", "SURVIVAL RESULTS": "RESULTADOS DA SOBREVIVÊNCIA", "SURVIVAL-HISTORY": "HISTÓRICO DE SOBREVIVÊNCIA",
    "STATE SAVE": "SALVAR ESTADO", "STATE LOAD": "CARREGAR ESTADO", "PROGRESS NOT SAVED": "NÃO SALVO",
}

DUMP = """&0Aqui você pode reabastecer o arsenal,
&0mas só conseguimos ficar no ar por
&160 segundos&0: a área está prestes a
&0se autodestruir.
#
&0Arme-se antes que tiremos você daí."""
TUNNELS = """&0Paramos os ventiladores por um
&0momento. Entre e arme-se com o
&0estoque que os detentos esconderam.
#
&0Calculamos que você tem &160 segundos&0."""
INORGANICS = """&0Detectamos mais materiais
&0inorgânicos na nave de osso.
&0Achamos que também é munição.
#
&0Você tem &145 segundos&0 para entrar e
&0se abastecer antes que tiremos você
&0desta área perigosa."""
BRIEFINGS = {
    "1.1.1": ("Entrada", """&0Libere a entrada para a equipe de
&0desembarque dos fuzileiros: tire as
&0barricadas de caixas e barris e
&0acabe com os &1xenomorfos&0 que
&0encontrar.
#
&0Os &1barris&0 são protegidos para o
&0transporte: sua 9 mm não fará nada
&0com eles. Procure outro jeito."""),
    "1.1.2": ("Complexo externo", """&0Encontre a sala de distribuição
&0principal e ative os três painéis
&0de controle. Assim você poderá
&0entrar mais fundo na colônia.
#
&0Pegue as &1cargas sísmicas&0: elas são
&0necessárias para derrubar os &1muros
&1provisórios&0."""),
    "1.1.3": ("Depósito de munição 1", DUMP), "1.1.4": ("Depósito de munição 2", DUMP), "1.1.5": ("Depósito de munição 3", DUMP),
    "1.2.2": ("Salas de recreação", """&0A retomada da colônia vai bem.
&0Mas, como temíamos, nosso pessoal
&0de &1segurança&0 está infectado e
&0precisa ser eliminado.
#
&0Acenda &1todas as luzes&0, destrua
&0tudo o que estiver vivo e recue
&0para que possamos retirar os corpos
&0e reocupar a área."""),
    "1.3.1": ("Laboratório médico", """&0Outra área da colônia está
&0totalmente infectada.
#
&0Elimine todas as &1formas de vida
&1hostis&0 para que os fuzileiros
&0protejam a área e retirem as
&0amostras suspeitas.
#
&0Recolha todas as &1placas&0 para
&0confirmar que ninguém levou
&0amostras sem sabermos."""),
    "1.4.1": ("Garagem", """&0Antes da infecção, alguns colonos
&0tentaram tirar amostras para lucrar,
&0supostamente a mando da Companhia.
#
&0Todas as caixas passavam pela
&0garagem. &1Destrua todas as caixas e
&1o conteúdo delas&0 para acabar com
&0esse contrabando."""),
    "1.5.4": ("Subnível atmosférico", """&0Esta seção é o depósito ideal de
&0casulos xenomorfos e a borda do que
&0achamos ser o ninho da Rainha.
#
&0Lançamos &1sintéticos&0 para proteger
&0os colonos, mas todos os colonos
&0estão &1infectados&0. Os &1sintéticos&0
&0continuam de guarda. Elimine-os para
&0chegar ao covil."""),
    "1.5.5": ("Passarelas de segurança", """&0Aqui você pode reabastecer o arsenal.
&0O calor do processador é enorme e
&0pode afogar os motores. Só
&0aguentamos &130 segundos&0."""),
    "1.6.1": ("Subsolo atmosférico", """&0Encontre os colonos que restam e
&0recupere as &1placas&0 deles para medir
&0a rapidez e o alcance da infecção.
#
&0Achamos que esses &1colonos&0 ainda
&0estão vivos. Vasculhe a área atrás
&0dos ninhos onde estão presos."""),
    "1.6.2": ("Covil da Rainha", """&0Parece que você encontrou a
&1Rainha&0. Elimine-a para apagarmos
&0todo sinal de vida e repovoarmos
&0a colônia.
#
&0Boa sorte."""),
    "2.1.1": ("Alojamentos", """&0A prisão caiu diante de uma &1nova&0
&0cepa de xenomorfos.
#
&0Destrua tudo o que estiver vivo e
&1procure os estoques de armas&0 dos
&0antigos detentos. Que nada pare você."""),
    "2.1.2": ("Refeitório", """&0Esta é uma área de segurança máxima.
#
&0Todos os presos desapareceram.
&0As &1placas&0 deles estão espalhadas
&0por toda a seção.
#
&1Recupere&0 todas as &1placas&0 para
&0avaliarmos a fundo do que essa
&0nova cepa é capaz."""),
    "2.1.3": ("Torre de reuniões", """&0Precisamos de acesso à &1Torre de
&1reuniões central&0. Pela idade das
&0máquinas, muitos painéis das
&0plataformas ficam longe dos
&0mecanismos.
#
&1Desça todos os elevadores&0 e &1abra
&1todas as portas&0 para liberar o
&0acesso a toda a torre."""),
    "2.2.2": ("Fundição de chumbo", """&0Sem manutenção, muitos &1canos de gás
&1pressurizado&0 da fundição se
&0deterioraram e entrar é muito
&0perigoso.
#
&0Encontre os painéis que alimentam
&0os &1jatos de chamas&0 e &1corte
&1o gás&0."""),
    "2.4.2": ("Túneis e dutos", TUNNELS), "2.4.3": ("Túneis e dutos", TUNNELS),
    "2.3.1": ("Mineração e fundição", """&0De novo, tudo indica um plano ilegal
&0para levar amostras à Terra por
&0dinheiro. Algo totalmente &1contrário&0
&0à religião da prisão.
#
&1Destrua todas as caixas&0 que possam
&0conter amostras e qualquer ser que
&0cruzar seu caminho."""),
    "2.3.2": ("Controle dos fornos", """&0O calor e a pressão estouraram
&0canos de vapor: a área é muito
&0perigosa.
#
&0Entre, encontre os painéis do
&1vapor&0 e &1feche-o&0 para que outra
&0equipe possa entrar em segurança."""),
    "2.6.2": ("Molde de chumbo", """&0Vamos deixar você numa área habitada
&0por uma &1cepa canina&0 de xenomorfos.
&0Ela é muito perigosa e frustrou
&0todas as tentativas de tomar a área.
#
&0Entre e &1libere todas as áreas&0
&0abrindo &1todas as portas pelos
&1painéis&0 da sala principal.
#"""),
    "2.6.3": ("Covil da Rainha", """&0Localizamos a Rainha. Precisamos
&0acabar com ela se quisermos refazer
&0a prisão para outros presos.
#
&1Destrua-a&0 e também &1a cria dela&0
&0para limparmos todo sinal dessa
&0coisa."""),
    "3.1.1": ("Túneis", """&0Achamos que a infecção saiu desta
&1nave de osso&0 abandonada. Ela
&0precisa ser explorada para acharmos
&0a origem dos xenomorfos neste
&0planeta.
#
&0Use os &1elevadores&0 biomecânicos e
&0abra caminho até a câmara do
&0piloto."""),
    "3.2.1": ("Câmara do piloto", """&0Destas câmaras se chega a toda a
&0nave de osso. Encontre a &1eclusa
&1ativa&0 para avançar.
#
&0A partir deste ponto central,
&0proteja cada seção para que nossas
&0equipes possam entrar."""),
    "3.3.1": ("Cânions e catacumbas", """&0Numa tentativa anterior de controlar
&0esta área, cepas &1caninas&0 de
&0xenomorfos escaparam.
#
&0Procure os covis ocultos onde elas
&0se escondem e &1destrua esses
&1xenomorfos&0."""),
    "3.2.2": ("Câmara do piloto", """&0Muito bem. Você voltou ao centro da
&0nave e abriu &1outra eclusa&0.
#
&0Não perca tempo. Ainda há áreas a
&0proteger e o tempo está acabando."""),
    "3.5.1": ("Segredos", """&0A última equipe de desembarque foi
&0capturada e infectada. Encontre-os
&0e mate-os para que não gerem mais
&0criaturas.
#
&0Pegue as &1placas&0 deles como prova
&0de que cada um foi &1eliminado&0."""),
    "3.5.2": ("Inorgânicos 1", """&0Detectamos materiais inorgânicos
&0perto de uma área de xenomorfos
&0adultos. Achamos que é munição.
#
&0Você tem &145 segundos&0 para entrar e
&0se abastecer antes que tiremos você."""),
    "3.2.3": ("Câmara do piloto", """&0Você voltou à &1câmara principal&0 da
&0nave. Seu esforço abriu outra seção
&0que podemos proteger.
#
&0Infelizmente, você deixou entrar
&0alguns &1xenomorfos&0. Melhor
&1acabar com eles&0 antes de seguir."""),
    "3.7.1": ("Elevadores de carga", """&0Colocamos &1sintéticos&0 aqui para
&1afastar&0 os &1contrabandistas&0 de
&0amostras. Não dá mais para retirá-los
&0e eles matam assim que veem você.
#
&0Segundo nossos dados, a Companhia
&0pode se dar ao luxo de perder esses...
&0funcionários. &1Elimine-os&0 para abrir
&0a área."""),
    "3.5.3": ("Inorgânicos 2", INORGANICS),
    "3.2.4": ("Câmara do piloto", """&0Você voltou à câmara principal da
&0nave. Outra seção se abriu. Pelo
&0número de guerreiros, você deve estar
&0bem no fundo da nave de osso."""),
    "3.8.1": ("Câmaras de ovos", """&0Achamos que você está &1perto&0 do
&1criadouro central&0, com ovos
&0suficientes para infectar qualquer
&0colônia.
#
&1Destrua&0 todos os &1ovos&0 pelo futuro
&0de quem visitar este lugar
&0desolado."""),
    "3.2.5": ("Câmara do piloto", """&0Você se aproxima das últimas seções
&0da &1nave de osso&0. Cuidado: segundo
&0nossos dados, uma &1Rainha&0 está
&0construindo um ninho.
#
&1Limpe a câmara principal&0 de toda
&0ameaça para recolhermos o piloto
&0morto."""),
    "3.9.1": ("Covil da Rainha", """&0Chegou a última tarefa.
#
&0Tudo termina onde começou.
#
&0&1Você&0 precisa conseguir.
#"""),
}

if __name__ == "__main__":
    write_pack("pt-BR", "Português (Brasil)", UI, LEVELS, ARENAS, DIFFICULTIES, COUNTED, TITLES, BRIEFINGS,
               "Conclua a seção {section}, nível {level}: {name}",
               "Conclua a seção {section}, nível {level} ({name}) com 100%: abates, segredos e objetivos",
               "Conclua a seção {section}, nível {level} ({name}) na dificuldade «{difficulty}»",
               "Encontre e conclua a seção {section}, suprimentos {level}: {name}", "Portuguese")
