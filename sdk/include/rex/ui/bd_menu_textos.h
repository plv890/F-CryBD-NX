// Blood Dragon settings menu: every text, in the six languages of the game's package.
// Order: English, Russian, French, German, Spanish, Italian. The Russian lines of Rex are the owner's, word for word
// (Blood-Dragon-Menu.html, 2026-12-24); the other languages are translations of them.
#pragma once

namespace rex::ui::bdmenu {

enum Idioma : int { kEn = 0, kRu, kFr, kDe, kEs, kIt, kIdiomas };

// The rows, in tab order (kFilaPrimera gives each tab's first one).
enum Fila : int {
  kFsr, kNitidez, kAniso, kPortatil, kDock, kDinamica, kLimite,
  kGiro, kGiroSens, kInvX, kInvY, kDistribucion, kZona, kVibra, kVibraFuerza,
  kIdiomaJuego, kActualizar, kCopia, kCache, kAnterior,
  kFps, kTelemetria, kRegistro, kFallos, kCarpeta,
  kFilas
};
inline constexpr int kPestanas = 4;
inline constexpr int kFilaPrimera[kPestanas + 1] = {kFsr, kGiro, kIdiomaJuego, kFps, kFilas};

struct Texto {
  const char* t[kIdiomas];
};

inline constexpr Texto kTitulo = {{"SETTINGS", "НАСТРОЙКИ", "PARAMÈTRES", "EINSTELLUNGEN", "AJUSTES", "IMPOSTAZIONI"}};
inline constexpr Texto kNombrePestana[kPestanas] = {
    {{"GRAPHICS", "ГРАФИКА", "GRAPHISMES", "GRAFIK", "GRÁFICOS", "GRAFICA"}},
    {{"CONTROLS", "УПРАВЛЕНИЕ", "COMMANDES", "STEUERUNG", "CONTROLES", "COMANDI"}},
    {{"SERVICE", "СЕРВИС", "SERVICE", "SERVICE", "SERVICIO", "SERVIZIO"}},
    {{"DIAGNOSTICS", "ДИАГНОСТИКА", "DIAGNOSTIC", "DIAGNOSE", "DIAGNÓSTICO", "DIAGNOSTICA"}},
};

inline constexpr Texto kNombreFila[kFilas] = {
    {{"FSR 1.0", "FSR 1.0", "FSR 1.0", "FSR 1.0", "FSR 1.0", "FSR 1.0"}},
    {{"RCAS sharpness", "Резкость RCAS", "Netteté RCAS", "RCAS-Schärfe", "Nitidez RCAS", "Nitidezza RCAS"}},
    {{"Anisotropy", "Анизотропия", "Anisotropie", "Anisotropie", "Anisotropía", "Anisotropia"}},
    {{"Handheld mode", "В портативном режиме", "Mode portable", "Im Handheld-Modus", "Modo portátil", "Modalità portatile"}},
    {{"Docked", "В док-станции", "Sur la station", "In der Station", "En la base", "Nella base"}},
    {{"Dynamic resolution", "Динамич. разрешение", "Résolution dynam.", "Dynam. Auflösung", "Resolución dinám.", "Risoluzione dinam."}},
    {{"Frame limit", "Лимит кадров", "Limite d'images", "Bildlimit", "Límite de FPS", "Limite di FPS"}},

    {{"Gyroscope", "Гироскоп", "Gyroscope", "Gyroskop", "Giroscopio", "Giroscopio"}},
    {{"Sensitivity", "Чувствительность", "Sensibilité", "Empfindlichkeit", "Sensibilidad", "Sensibilità"}},
    {{"Invert X", "Инверсия X", "Inverser X", "X umkehren", "Invertir X", "Inverti X"}},
    {{"Invert Y", "Инверсия Y", "Inverser Y", "Y umkehren", "Invertir Y", "Inverti Y"}},
    {{"Layout", "Раскладка", "Disposition", "Tastenbelegung", "Distribución", "Disposizione"}},
    {{"Dead zone", "Мёртвая зона", "Zone morte", "Totzone", "Zona muerta", "Zona morta"}},
    {{"HD Rumble", "HD Rumble", "HD Rumble", "HD Rumble", "HD Rumble", "HD Rumble"}},
    {{"Rumble strength", "Сила вибрации", "Force de vibration", "Vibrationsstärke", "Fuerza de vibración", "Forza vibrazione"}},

    {{"Game language", "Язык игры", "Langue du jeu", "Spielsprache", "Idioma del juego", "Lingua del gioco"}},
    {{"Update", "Обновление", "Mise à jour", "Update", "Actualización", "Aggiornamento"}},
    {{"Back up saves", "Копия сохранений", "Copie des sauvegardes", "Spielstände sichern", "Copia de partidas", "Copia salvataggi"}},
    {{"Clear shader cache", "Очистить кеш шейдеров", "Vider le cache shaders", "Shader-Cache leeren", "Vaciar caché de shaders", "Svuota cache shader"}},
    {{"Restore previous version", "Вернуть прошлую версию", "Version précédente", "Vorherige Version", "Versión anterior", "Versione precedente"}},

    {{"FPS counter", "Счётчик FPS", "Compteur FPS", "FPS-Anzeige", "Contador de FPS", "Contatore FPS"}},
    {{"Telemetry", "Телеметрия", "Télémétrie", "Telemetrie", "Telemetría", "Telemetria"}},
    {{"Log", "Журнал", "Journal", "Protokoll", "Registro", "Registro"}},
    {{"Crash reports", "Отчёты о сбоях", "Rapports de plantage", "Absturzberichte", "Informes de fallos", "Rapporti di crash"}},
    {{"Report folder", "Папка отчётов", "Dossier des rapports", "Berichtsordner", "Carpeta de informes", "Cartella rapporti"}},
};

// Rex's lines. The log row has one per value (kFraseRegistro).
inline constexpr Texto kFrase[kFilas] = {
    {{"Draws the picture up to screen size. They rebuilt half my skull like that.",
      "Дорисовывает картинку до размера экрана. Мне так полчерепа восстановили.",
      "Complète l'image jusqu'à la taille de l'écran. On m'a refait la moitié du crâne comme ça.",
      "Rechnet das Bild auf Bildschirmgröße hoch. So haben sie mir den halben Schädel geflickt.",
      "Completa la imagen hasta el tamaño de la pantalla. Así me rehicieron medio cráneo.",
      "Completa l'immagine fino alla misura dello schermo. A me hanno rifatto mezzo cranio così."}},
    {{"Crank up the sharpness. If I've got a halo round my damn head, turn it the hell down.",
      "Добавь резкости. Если у меня вокруг башки нимб, убавь к чёрту.",
      "Mets plus de netteté. Si j'ai une auréole autour de la caboche, baisse-moi ce bordel.",
      "Mehr Schärfe. Hab ich einen Heiligenschein um die Rübe, dreh's zum Teufel runter.",
      "Dale nitidez. Si me sale una aureola en la cabezota, bájala de una puñetera vez.",
      "Dai più nitidezza. Se ho l'aureola intorno alla zucca, abbassala, diavolo."}},
    {{"Makes the road crisper in the distance. I like to know in advance which mine I'll step on.",
      "Делает дорогу чётче вдали. Люблю заранее знать, на какую мину наступлю.",
      "Rend la route plus nette au loin. J'aime savoir d'avance sur quelle mine je vais marcher.",
      "Macht die Straße in der Ferne klarer. Ich weiß gern vorher, auf welche Mine ich trete.",
      "Hace más nítido el camino a lo lejos. Me gusta saber de antemano qué mina voy a pisar.",
      "Rende più nitida la strada in lontananza. Mi piace sapere prima su quale mina finirò."}},
    {{"Resolution in your hands. The higher you set it, the sooner you'll crawl to a wall socket.",
      "Разрешение в руках. Чем выше ставишь, тем скорее поползёшь к розетке.",
      "La résolution en main. Plus tu montes, plus vite tu ramperas vers une prise.",
      "Auflösung in der Hand. Je höher du gehst, desto eher kriechst du zur Steckdose.",
      "La resolución en las manos. Cuanto más la subas, antes te arrastrarás hasta un enchufe.",
      "La risoluzione in mano. Più la alzi, prima striscerai verso una presa."}},
    {{"Resolution on the TV. Let daddy see every pore on a dragon's ass.",
      "Разрешение на телике. Дай папочке разглядеть каждую пору на заднице дракона.",
      "La résolution sur la télé. Laisse papa admirer chaque pore du cul du dragon.",
      "Auflösung am Fernseher. Lass Papa jede Pore am Drachenarsch sehen.",
      "La resolución en la tele. Deja que papi vea cada poro del culo del dragón.",
      "La risoluzione sulla TV. Fai vedere a paparino ogni poro del culo del drago."}},
    {{"Lowers the resolution in heavy scenes. Better a blur than me dying frame by frame.",
      "В тяжёлых сценах снижает разрешение. Пусть лучше мылит, чем я сдохну по кадрам.",
      "Baisse la résolution dans les scènes lourdes. Mieux vaut du flou que crever image par image.",
      "Senkt in schweren Szenen die Auflösung. Lieber matschig, als dass ich Bild für Bild verrecke.",
      "Baja la resolución en escenas pesadas. Mejor borroso que palmarla fotograma a fotograma.",
      "Abbassa la risoluzione nelle scene pesanti. Meglio sfocato che crepare fotogramma per fotogramma."}},
    {{"30 frames per second. Take the limiter off and we'll see what this shit can do.",
      "30 кадров в секунду. Сними ограничитель и посмотрим, на что эта хрень способна.",
      "30 images par seconde. Vire le limiteur et on verra ce que cette merde a dans le ventre.",
      "30 Bilder pro Sekunde. Nimm die Bremse raus, mal sehen, was der Scheiß draufhat.",
      "30 fotogramas por segundo. Quita el limitador y veremos de qué es capaz esta mierda.",
      "30 fotogrammi al secondo. Togli il limitatore e vediamo cosa sa fare 'sta merda."}},

    {{"Tilt the controller to aim. With ZL I can at least scratch my balls between fights.",
      "Наклоняй контроллер, чтобы целиться. С ZL я хотя бы смогу почесать яйца между боями.",
      "Incline la manette pour viser. Avec ZL, je peux au moins me gratter les couilles entre deux combats.",
      "Neig den Controller zum Zielen. Mit ZL kann ich mir zwischen den Kämpfen wenigstens die Eier kratzen.",
      "Inclina el mando para apuntar. Con ZL al menos podré rascarme los huevos entre combates.",
      "Inclina il controller per mirare. Con ZL almeno posso grattarmi le palle tra uno scontro e l'altro."}},
    {{"How far a tilt moves the sight. Sneezed and shot up the ceiling? Turn it down.",
      "Как сильно двигается прицел от наклона. Чихнул и расстрелял потолок? Убавь.",
      "De combien l'inclinaison déplace le viseur. T'as éternué et mitraillé le plafond ? Baisse.",
      "Wie stark die Neigung das Visier bewegt. Geniest und die Decke zerschossen? Runterdrehen.",
      "Cuánto mueve la mira al inclinar. ¿Estornudaste y acribillaste el techo? Bájala.",
      "Quanto l'inclinazione sposta il mirino. Hai starnutito e crivellato il soffitto? Abbassa."}},
    {{"Flips the horizontal. You go right, I aim left. Great plan, private.",
      "Разворачивает горизонталь. Ведёшь вправо, я целюсь влево. Отличный план, рядовой.",
      "Inverse l'horizontale. Tu vas à droite, je vise à gauche. Excellent plan, soldat.",
      "Dreht die Horizontale um. Du ziehst nach rechts, ich ziele nach links. Toller Plan, Soldat.",
      "Invierte la horizontal. Tú vas a la derecha, yo apunto a la izquierda. Gran plan, soldado.",
      "Inverte l'orizzontale. Tu vai a destra, io miro a sinistra. Ottimo piano, soldato."}},
    {{"Swaps up and down. Who let a pilot into the infantry?",
      "Меняет верх и низ местами. Кто пустил пилота в пехоту?",
      "Échange le haut et le bas. Qui a laissé un pilote entrer dans l'infanterie ?",
      "Vertauscht oben und unten. Wer hat den Piloten in die Infanterie gelassen?",
      "Cambia arriba por abajo. ¿Quién metió a un piloto en infantería?",
      "Scambia l'alto e il basso. Chi ha fatto entrare un pilota in fanteria?"}},
    {{"Nintendo or Xbox. Make up your mind where your motherfucking A button is.",
      "Nintendo или Xbox. Определись уже, где у тебя, мать твою, кнопка А.",
      "Nintendo ou Xbox. Décide-toi, putain, il est où ton bouton A ?",
      "Nintendo oder Xbox. Entscheid dich endlich, wo dein verdammter A-Knopf sitzt.",
      "Nintendo o Xbox. Decide de una vez dónde coño tienes el botón A.",
      "Nintendo o Xbox. Deciditi, porca puttana: dov'è il tuo tasto A?"}},
    {{"Ignores small stick drift. If I crawl onto a mine by myself, add a couple of percent.",
      "Игнорирует мелкие отклонения стика. Если я сам ползу к мине, добавь пару процентов.",
      "Ignore les petits écarts du stick. Si je rampe tout seul vers une mine, ajoute quelques pour cent.",
      "Ignoriert kleine Stick-Ausschläge. Kriech ich von selbst auf eine Mine zu, gib ein paar Prozent drauf.",
      "Ignora los pequeños desvíos del stick. Si me arrastro solo hacia una mina, súbela un par de puntos.",
      "Ignora i piccoli scarti dello stick. Se striscio da solo verso una mina, aggiungi qualche punto."}},
    {{"Rumble when you shoot. At last this piece of plastic shit has some recoil.",
      "Вибрация при стрельбе. Наконец-то у этой пластмассовой хрени появилась отдача.",
      "Vibre quand tu tires. Enfin du recul dans cette merde en plastique.",
      "Vibration beim Schießen. Endlich hat dieser Plastikscheiß einen Rückstoß.",
      "Vibra al disparar. Por fin esta mierda de plástico tiene retroceso.",
      "Vibra quando spari. Finalmente 'sta merda di plastica ha un rinculo."}},
    {{"Rumble strength. I got a new hand for free. You probably won't.",
      "Сила вибрации. Мне кисть заменили бесплатно. Тебе вряд ли.",
      "Force des vibrations. Moi, on m'a changé la main gratis. Toi, ça m'étonnerait.",
      "Stärke der Vibration. Mir haben sie die Hand gratis ersetzt. Dir wohl kaum.",
      "Fuerza de la vibración. A mí me cambiaron la mano gratis. A ti, lo dudo.",
      "Forza della vibrazione. A me la mano l'hanno cambiata gratis. A te, ne dubito."}},

    {{"Pick the game's language. Command wants me to swear in the local tongue again.",
      "Выбери язык игры. Командование опять хочет, чтобы я матерился на местном.",
      "Choisis la langue du jeu. Le commandement veut encore que je jure dans la langue locale.",
      "Wähl die Spielsprache. Das Kommando will wieder, dass ich in der Landessprache fluche.",
      "Elige el idioma del juego. El mando quiere otra vez que diga tacos en la lengua local.",
      "Scegli la lingua del gioco. Il comando vuole di nuovo che bestemmi nella lingua locale."}},
    {{"Check what they've sewn onto me in the new version. A second gun, I hope.",
      "Проверить, что мне там пришили в новой версии. Надеюсь, вторую пушку.",
      "Voir ce qu'on m'a greffé dans la nouvelle version. Un deuxième flingue, j'espère.",
      "Nachsehen, was sie mir in der neuen Version angenäht haben. Hoffentlich eine zweite Knarre.",
      "Mira qué me han cosido en la nueva versión. Ojalá sea una segunda pistola.",
      "Guarda cosa mi hanno cucito addosso nella nuova versione. Spero un secondo cannone."}},
    {{"Copy your saves to the SD card. Last time they put me together from what was left.",
      "Сделай копию сохранений на SD. В прошлый раз меня собрали из того, что осталось.",
      "Copie tes sauvegardes sur la SD. La dernière fois, on m'a remonté avec ce qui restait.",
      "Sichere die Spielstände auf SD. Letztes Mal haben sie mich aus den Resten zusammengebaut.",
      "Copia las partidas a la SD. La última vez me montaron con lo que quedaba.",
      "Copia i salvataggi sulla SD. L'ultima volta mi hanno rimontato con quel che restava."}},
    {{"Clear the shader cache. Then everything gets built again. Go get a beer meanwhile.",
      "Очистить кэш шейдеров. Потом всё собирать заново. Сходи пока за пивом.",
      "Vider le cache des shaders. Après, il faut tout reconstruire. Va te chercher une bière.",
      "Shader-Cache leeren. Danach wird alles neu gebaut. Hol dir solange ein Bier.",
      "Vaciar la caché de shaders. Luego hay que montarlo todo otra vez. Ve a por una cerveza.",
      "Svuota la cache degli shader. Poi si ricostruisce tutto. Intanto vai a prenderti una birra."}},
    {{"Bring back the previous version. First time I've seen an army officially allow a retreat.",
      "Вернуть прошлую версию. Первый раз вижу, чтобы армия официально разрешила отступать.",
      "Revenir à la version précédente. C'est la première fois que l'armée autorise officiellement la retraite.",
      "Zurück zur vorherigen Version. Zum ersten Mal erlaubt die Armee offiziell den Rückzug.",
      "Volver a la versión anterior. Es la primera vez que el ejército autoriza oficialmente la retirada.",
      "Torna alla versione precedente. È la prima volta che l'esercito autorizza ufficialmente la ritirata."}},

    {{"Shows frames per second. If you can count them yourself, things are shit.",
      "Показывает кадры в секунду. Если их можно сосчитать самому, дело хреново.",
      "Affiche les images par seconde. Si tu peux les compter toi-même, c'est la merde.",
      "Zeigt Bilder pro Sekunde. Wenn du sie selbst zählen kannst, sieht's scheiße aus.",
      "Muestra los fotogramas por segundo. Si puedes contarlos tú mismo, la cosa está jodida.",
      "Mostra i fotogrammi al secondo. Se riesci a contarli da solo, siamo nella merda."}},
    {{"Writes the readings to the SD card. HQ wants to know where the memory went. So do I.",
      "Пишет показатели на SD. Штаб хочет знать, куда делась память. Я тоже.",
      "Note les mesures sur la SD. Le QG veut savoir où est passée la mémoire. Moi aussi.",
      "Schreibt die Messwerte auf SD. Das HQ will wissen, wo der Speicher geblieben ist. Ich auch.",
      "Apunta las medidas en la SD. El cuartel quiere saber adónde fue la memoria. Yo también.",
      "Scrive i dati sulla SD. Il quartier generale vuole sapere dov'è finita la memoria. Anch'io."}},
    {{nullptr, nullptr, nullptr, nullptr, nullptr, nullptr}},  // kFraseRegistro
    {{"Writes down how I croaked. If it gets the time. Then hand my last words to the techies.",
      "Запишет, как я сдох. Если успеет. Потом отдашь технарям мои последние слова.",
      "Note comment j'ai crevé. S'il a le temps. Tu donneras mes derniers mots aux techniciens.",
      "Hält fest, wie ich verreckt bin. Wenn die Zeit reicht. Gib den Technikern meine letzten Worte.",
      "Apunta cómo la palmé. Si le da tiempo. Luego entrega mis últimas palabras a los técnicos.",
      "Scrive come sono crepato. Se fa in tempo. Poi darai ai tecnici le mie ultime parole."}},
    {{"Shows where the reports are on the SD card. A folder of evidence against the programmers.",
      "Покажет, где на SD лежат отчёты. Папка с уликами против программистов.",
      "Montre où sont les rapports sur la SD. Un dossier de preuves contre les programmeurs.",
      "Zeigt, wo die Berichte auf der SD liegen. Ein Ordner voller Beweise gegen die Programmierer.",
      "Muestra dónde están los informes en la SD. Una carpeta con pruebas contra los programadores.",
      "Mostra dove sono i rapporti sulla SD. Una cartella di prove contro i programmatori."}},
};

inline constexpr Texto kFraseRegistro[3] = {
    {{"We're saving paper. I'll blow up the trees myself.", "Бумагу экономим. Деревья я сам взорву.",
      "On économise le papier. Les arbres, je les ferai sauter moi-même.",
      "Wir sparen Papier. Die Bäume sprenge ich selbst.", "Ahorramos papel. Los árboles ya los vuelo yo.",
      "Risparmiamo carta. Gli alberi li faccio saltare io."}},
    {{"Write down the screwups only. There's no room for heroics.",
      "Записывай только косяки. На подвиги места не хватит.",
      "Note seulement les conneries. Pour les exploits, il n'y a pas la place.",
      "Schreib nur die Patzer auf. Für Heldentaten reicht der Platz nicht.",
      "Apunta solo las cagadas. Para las hazañas no hay sitio.",
      "Scrivi solo le cazzate. Per le imprese non c'è spazio."}},
    {{"A detailed log for one launch. Holy fuck. Now we're an RPG. Where's my plus two to charisma?",
      "Подробный журнал на один запуск. Охуеть. Теперь у нас RPG. Где мой плюс два к харизме?",
      "Un journal détaillé pour un lancement. Putain de merde. C'est un RPG maintenant. Il est où, mon +2 en charisme ?",
      "Ein ausführliches Protokoll für einen Start. Heilige Scheiße. Jetzt sind wir ein RPG. Wo ist mein Plus zwei auf Charisma?",
      "Un registro detallado para un arranque. Hostia puta. Ahora somos un RPG. ¿Y mi más dos de carisma?",
      "Un registro dettagliato per un avvio. Porca troia. Adesso siamo un GDR. Dov'è il mio più due al carisma?"}},
};

// Values
inline constexpr Texto kSi = {{"ON", "ВКЛ", "OUI", "EIN", "SÍ", "SÌ"}};
inline constexpr Texto kNo = {{"OFF", "ВЫКЛ", "NON", "AUS", "NO", "NO"}};
inline constexpr Texto kHasta = {{"Up to %s", "До %s", "Max. %s", "Bis %s", "Hasta %s", "Fino a %s"}};
inline constexpr Texto kSinLimite = {{"No limit", "Без лимита", "Sans limite", "Ohne Limit", "Sin límite", "Senza limite"}};
inline constexpr Texto kConZl = {{"While holding ZL", "При зажатом ZL", "ZL maintenu", "Bei gehaltenem ZL", "Al mantener ZL", "Tenendo ZL"}};
inline constexpr Texto kSiempre = {{"Always", "Всегда", "Toujours", "Immer", "Siempre", "Sempre"}};
inline constexpr Texto kAuto = {{"Auto", "Авто", "Auto", "Auto", "Auto", "Auto"}};
inline constexpr Texto kLocal = {{"Local", "Локально", "Local", "Lokal", "Local", "Locale"}};
inline constexpr Texto kErrores = {{"Errors", "Ошибки", "Erreurs", "Fehler", "Errores", "Errori"}};
inline constexpr Texto kUnaVez = {{"One launch", "На один запуск", "Un lancement", "Ein Start", "Un arranque", "Un avvio"}};
inline constexpr const char* kNombreIdioma[7] = {"", "English", "Русский", "Français", "Deutsch", "Español", "Italiano"};

// Facts under the picture
inline constexpr Texto kNotaFsr = {{"The picture already has the screen's size: FSR and sharpness change nothing here.",
    "Картинка уже в размер экрана: здесь FSR и резкость ничего не меняют.",
    "L'image a déjà la taille de l'écran : FSR et netteté ne changent rien ici.",
    "Das Bild hat schon Bildschirmgröße: FSR und Schärfe ändern hier nichts.",
    "La imagen ya tiene el tamaño de la pantalla: FSR y nitidez no cambian nada aquí.",
    "L'immagine ha già la misura dello schermo: qui FSR e nitidezza non cambiano nulla."}};
inline constexpr Texto kNotaResAlta = {{"Above 720p the game runs slower.", "Выше 720p игра работает медленнее.",
    "Au-dessus de 720p, le jeu ralentit.", "Über 720p läuft das Spiel langsamer.",
    "Por encima de 720p el juego va más lento.", "Sopra i 720p il gioco rallenta."}};
inline constexpr Texto kNotaDinamica = {{"The chosen resolution becomes the ceiling.", "Выбранное разрешение становится потолком.",
    "La résolution choisie devient le maximum.", "Die gewählte Auflösung wird zur Obergrenze.",
    "La resolución elegida pasa a ser el máximo.", "La risoluzione scelta diventa il massimo."}};
inline constexpr Texto kNotaLimite = {{"The console's clocks stay the same. The battery may drain faster.",
    "Частоты консоли не меняются. Батарея может садиться быстрее.",
    "Les fréquences de la console ne changent pas. La batterie peut se vider plus vite.",
    "Die Taktraten der Konsole bleiben gleich. Der Akku kann schneller leer werden.",
    "Las frecuencias de la consola no cambian. La batería puede gastarse antes.",
    "Le frequenze della console non cambiano. La batteria può scaricarsi prima."}};
inline constexpr Texto kNotaGiro = {{"Tilt the controller: the sight on the picture moves the same way.",
    "Наклони контроллер: прицел на картинке двигается так же.",
    "Incline la manette : le viseur de l'image bouge de la même façon.",
    "Neig den Controller: Das Visier im Bild bewegt sich genauso.",
    "Inclina el mando: la mira de la imagen se mueve igual.",
    "Inclina il controller: il mirino nell'immagine si muove allo stesso modo."}};
inline constexpr Texto kNotaNintendo = {{"By letter: A on the right confirms. The game's icons match.", "По буквам: подтвердить это A справа. Иконки в игре такие же.",
    "Par lettre : A, à droite, valide. Icônes du jeu assorties.", "Nach Buchstaben: A rechts bestätigt. Symbole im Spiel passen.",
    "Por letra: A, a la derecha, confirma. Iconos a juego.", "Per lettera: A, a destra, conferma. Icone di gioco uguali."}};
inline constexpr Texto kNotaXbox = {{"By position: B at the bottom confirms. The game's icons match.", "По месту: подтвердить это B снизу. Иконки в игре такие же.",
    "Par position : B, en bas, valide. Icônes du jeu assorties.", "Nach Position: B unten bestätigt. Symbole im Spiel passen.",
    "Por posición: B, abajo, confirma. Iconos a juego.", "Per posizione: B, in basso, conferma. Icone di gioco uguali."}};
inline constexpr Texto kNotaZona = {{"Move the sticks to check. Too much costs precision.", "Подвигай стики для проверки. Лишнее снижает точность.",
    "Bouge les sticks pour vérifier. Trop réduit la précision.", "Beweg die Sticks zum Prüfen. Zu viel kostet Präzision.",
    "Mueve los sticks para probar. Demasiado resta precisión.", "Muovi gli stick per provare. Troppa toglie precisione."}};
inline constexpr Texto kNotaAuto = {{"From the console: %s", "Из настроек консоли: %s", "D'après la console : %s", "Von der Konsole: %s",
    "Según la consola: %s", "Dalla console: %s"}};
inline constexpr Texto kNotaVersion = {{"Installed version: %s", "Установлена версия: %s", "Version installée : %s", "Installierte Version: %s",
    "Versión instalada: %s", "Versione installata: %s"}};
inline constexpr Texto kNotaVersionNueva = {{"Installed: %s. Available: %s.", "Установлена: %s. Доступна: %s.",
    "Installée : %s. Disponible : %s.", "Installiert: %s. Verfügbar: %s.", "Instalada: %s. Disponible: %s.",
    "Installata: %s. Disponibile: %s."}};
inline constexpr Texto kNotaSinAnterior = {{"There is no previous version on the card.", "Прошлой версии на карте нет.",
    "Aucune version précédente sur la carte.", "Keine vorherige Version auf der Karte.", "No hay una versión anterior en la tarjeta.",
    "Nessuna versione precedente sulla scheda."}};
inline constexpr Texto kNotaVersiones = {{"Now: %s. Previous: %s.", "Сейчас: %s. Прошлая: %s.", "Actuelle : %s. Précédente : %s.",
    "Jetzt: %s. Vorherige: %s.", "Actual: %s. Anterior: %s.", "Attuale: %s. Precedente: %s."}};
inline constexpr Texto kNotaTelemetria = {{"Frames per second, frame time and memory, on this card only. Nothing is sent.",
    "Кадры в секунду, время кадра и память, только на эту карту. Никуда не отправляется.",
    "Images par seconde, temps d'image et mémoire, sur cette carte seulement. Rien n'est envoyé.",
    "Bilder pro Sekunde, Bildzeit und Speicher, nur auf dieser Karte. Nichts wird gesendet.",
    "Fotogramas por segundo, tiempo y memoria, solo en esta tarjeta. No se envía nada.",
    "Fotogrammi al secondo, tempo e memoria, solo su questa scheda. Non si invia nulla."}};
inline constexpr Texto kNotaRegistro = {{"The files stay on the SD card, 20 MB at most.", "Файлы остаются на SD-карте, не больше 20 МБ.",
    "Les fichiers restent sur la carte SD, 20 Mo maximum.", "Die Dateien bleiben auf der SD-Karte, höchstens 20 MB.",
    "Los archivos se quedan en la SD, 20 MB como máximo.", "I file restano sulla scheda SD, al massimo 20 MB."}};
inline constexpr Texto kNotaFallos = {{"If the console freezes completely, there may be no report.",
    "При полном зависании отчёт может не записаться.", "Si la console se fige totalement, il peut n'y avoir aucun rapport.",
    "Friert die Konsole ganz ein, fehlt der Bericht womöglich.", "Si la consola se cuelga del todo, puede no haber informe.",
    "Se la console si blocca del tutto, il rapporto può mancare."}};

// Keys
inline constexpr Texto kTeclaElegir = {{"Select", "Выбрать", "Choisir", "Wählen", "Elegir", "Scegli"}};
inline constexpr Texto kTeclaAplicar = {{"Apply", "Применить", "Appliquer", "Anwenden", "Aplicar", "Applica"}};
inline constexpr Texto kTeclaAtras = {{"Back", "Назад", "Retour", "Zurück", "Atrás", "Indietro"}};
inline constexpr Texto kTeclaJugar = {{"Start game", "Запустить игру", "Lancer le jeu", "Spiel starten", "Iniciar juego", "Avvia il gioco"}};

// Dialogs
inline constexpr Texto kCancelar = {{"Cancel", "Отмена", "Annuler", "Abbrechen", "Cancelar", "Annulla"}};
inline constexpr Texto kCacheTitulo = {{"CLEAR THE SHADER CACHE?", "ОЧИСТИТЬ КЕШ ШЕЙДЕРОВ?", "VIDER LE CACHE DES SHADERS ?",
    "SHADER-CACHE LEEREN?", "¿VACIAR LA CACHÉ DE SHADERS?", "SVUOTARE LA CACHE DEGLI SHADER?"}};
inline constexpr Texto kCacheCuerpo = {{"The shaders will have to be prepared again. There may be stutters.",
    "Шейдеры придётся подготовить заново. Возможны задержки.",
    "Il faudra préparer à nouveau les shaders. Des saccades sont possibles.",
    "Die Shader müssen neu vorbereitet werden. Ruckler sind möglich.",
    "Habrá que preparar los shaders de nuevo. Puede haber tirones.",
    "Gli shader andranno preparati di nuovo. Possibili scatti."}};
inline constexpr Texto kCacheBoton = {{"Clear cache", "Очистить кеш", "Vider le cache", "Cache leeren", "Vaciar caché", "Svuota cache"}};
inline constexpr Texto kCacheHecho = {{"The cache is cleared.", "Кеш очищен.", "Le cache est vidé.", "Der Cache ist geleert.",
    "La caché está vacía.", "La cache è stata svuotata."}};
inline constexpr Texto kCacheVacio = {{"The cache is already empty.", "Кеш уже пуст.", "Le cache est déjà vide.", "Der Cache ist schon leer.",
    "La caché ya estaba vacía.", "La cache è già vuota."}};
inline constexpr Texto kErrorArchivo = {{"Could not do it: %s", "Не получилось: %s", "Échec : %s", "Fehlgeschlagen: %s", "No se pudo: %s",
    "Non riuscito: %s"}};
inline constexpr Texto kCopiaTitulo = {{"BACK UP THE SAVES?", "СОЗДАТЬ КОПИЮ СОХРАНЕНИЙ?", "COPIER LES SAUVEGARDES ?",
    "SPIELSTÄNDE SICHERN?", "¿COPIAR LAS PARTIDAS?", "COPIARE I SALVATAGGI?"}};
inline constexpr Texto kCopiaCuerpo = {{"To: %s\nSize: %s. Free: %s.\nYour current saves stay where they are.",
    "Куда: %s\nРазмер: %s. Свободно: %s.\nТекущие сохранения останутся на месте.",
    "Vers : %s\nTaille : %s. Libre : %s.\nTes sauvegardes actuelles restent en place.",
    "Ziel: %s\nGröße: %s. Frei: %s.\nDie aktuellen Spielstände bleiben, wo sie sind.",
    "Destino: %s\nTamaño: %s. Libre: %s.\nLas partidas actuales se quedan donde están.",
    "Destinazione: %s\nDimensione: %s. Liberi: %s.\nI salvataggi attuali restano al loro posto."}};
inline constexpr Texto kCopiaBoton = {{"Make a copy", "Создать копию", "Créer la copie", "Kopie anlegen", "Crear copia", "Crea copia"}};
inline constexpr Texto kCopiaHecha = {{"The copy is ready and verified:\n%s", "Копия готова и проверена:\n%s", "La copie est prête et vérifiée :\n%s",
    "Die Kopie ist fertig und geprüft:\n%s", "La copia está lista y comprobada:\n%s", "La copia è pronta e verificata:\n%s"}};
inline constexpr Texto kCopiaNada = {{"There are no saves yet.", "Сохранений пока нет.", "Il n'y a pas encore de sauvegardes.",
    "Es gibt noch keine Spielstände.", "Todavía no hay partidas.", "Non ci sono ancora salvataggi."}};
inline constexpr Texto kSinEspacio = {{"Not enough free space on the card.", "На карте не хватает места.", "Pas assez de place sur la carte.",
    "Zu wenig Platz auf der Karte.", "No hay espacio suficiente en la tarjeta.", "Spazio insufficiente sulla scheda."}};
inline constexpr Texto kAnteriorTitulo = {{"RESTORE THE PREVIOUS VERSION?", "ВЕРНУТЬ ПРОШЛУЮ ВЕРСИЮ?", "REVENIR À LA VERSION PRÉCÉDENTE ?",
    "VORHERIGE VERSION ZURÜCKHOLEN?", "¿VOLVER A LA VERSIÓN ANTERIOR?", "TORNARE ALLA VERSIONE PRECEDENTE?"}};
inline constexpr Texto kAnteriorCuerpo = {{"Now: %s. Previous: %s.\nThe game will then close. Start it again.",
    "Сейчас: %s. Прошлая: %s.\nПосле этого игра закроется. Запусти её снова.",
    "Actuelle : %s. Précédente : %s.\nLe jeu se fermera ensuite. Relance-le.",
    "Jetzt: %s. Vorherige: %s.\nDanach schließt sich das Spiel. Starte es neu.",
    "Actual: %s. Anterior: %s.\nDespués el juego se cerrará. Vuelve a abrirlo.",
    "Attuale: %s. Precedente: %s.\nPoi il gioco si chiuderà. Riavvialo."}};
inline constexpr Texto kAnteriorBoton = {{"Restore", "Вернуть", "Revenir", "Zurückholen", "Volver", "Ripristina"}};
inline constexpr Texto kSalirTitulo = {{"UNSAVED CHANGES", "ЕСТЬ НЕСОХРАНЁННЫЕ ПРАВКИ", "MODIFICATIONS NON ENREGISTRÉES", "NICHT GESPEICHERTE ÄNDERUNGEN",
    "CAMBIOS SIN GUARDAR", "MODIFICHE NON SALVATE"}};
inline constexpr Texto kSalirAplicar = {{"Apply and start", "Применить и запустить", "Appliquer et lancer", "Anwenden und starten",
    "Aplicar e iniciar", "Applica e avvia"}};
inline constexpr Texto kSalirSeguir = {{"Keep editing", "Продолжить настройку", "Continuer les réglages", "Weiter einstellen",
    "Seguir ajustando", "Continua a regolare"}};
inline constexpr Texto kSalirDescartar = {{"Don't save", "Не сохранять", "Ne pas enregistrer", "Nicht speichern", "No guardar", "Non salvare"}};
inline constexpr Texto kInformesTitulo = {{"REPORT FOLDER", "ПАПКА ОТЧЁТОВ", "DOSSIER DES RAPPORTS", "BERICHTSORDNER", "CARPETA DE INFORMES",
    "CARTELLA DEI RAPPORTI"}};
inline constexpr Texto kInformesUltimo = {{"%s\nLatest file: %s\n%s", "%s\nПоследний файл: %s\n%s", "%s\nDernier fichier : %s\n%s",
    "%s\nLetzte Datei: %s\n%s", "%s\nÚltimo archivo: %s\n%s", "%s\nUltimo file: %s\n%s"}};
inline constexpr Texto kInformesNada = {{"%s\nThere are no reports yet.", "%s\nОтчётов пока нет.", "%s\nAucun rapport pour l'instant.",
    "%s\nNoch keine Berichte.", "%s\nTodavía no hay informes.", "%s\nAncora nessun rapporto."}};
inline constexpr Texto kGuardado = {{"Saved", "Сохранено", "Enregistré", "Gespeichert", "Guardado", "Salvato"}};
inline constexpr Texto kGuardadoMal = {{"The settings could not be written to the card", "Не удалось записать настройки на карту",
    "Impossible d'écrire les réglages sur la carte", "Einstellungen konnten nicht geschrieben werden",
    "No se pudieron escribir los ajustes en la tarjeta", "Impossibile scrivere le impostazioni sulla scheda"}};

// Update screen (moved into the menu)
inline constexpr Texto kUpdTitulo = {{"UPDATE", "ОБНОВЛЕНИЕ", "MISE À JOUR", "UPDATE", "ACTUALIZACIÓN", "AGGIORNAMENTO"}};
inline constexpr Texto kUpdBuscando = {{"Checking for a new version...", "Ищу новую версию...", "Recherche d'une nouvelle version...",
    "Suche nach einer neuen Version...", "Buscando una versión nueva...", "Ricerca di una nuova versione..."}};
inline constexpr Texto kUpdDisponible = {{"Installed: %s\nAvailable: %s (%u MB)\nSaves and settings will not change.",
    "Установлена: %s\nДоступна: %s (%u МБ)\nСохранения и настройки не изменятся.",
    "Installée : %s\nDisponible : %s (%u Mo)\nSauvegardes et réglages ne changent pas.",
    "Installiert: %s\nVerfügbar: %s (%u MB)\nSpielstände und Einstellungen bleiben gleich.",
    "Instalada: %s\nDisponible: %s (%u MB)\nLas partidas y los ajustes no cambian.",
    "Installata: %s\nDisponibile: %s (%u MB)\nSalvataggi e impostazioni non cambiano."}};
inline constexpr Texto kUpdAlDia = {{"Installed: %s\nThere is no newer version.", "Установлена: %s\nНовее версии нет.",
    "Installée : %s\nPas de version plus récente.", "Installiert: %s\nEs gibt keine neuere Version.",
    "Instalada: %s\nNo hay una versión más nueva.", "Installata: %s\nNon c'è una versione più recente."}};
inline constexpr Texto kUpdSinRed = {{"Installed: %s\nNo internet connection. The other settings still work.",
    "Установлена: %s\nНет интернета. Остальные настройки доступны.",
    "Installée : %s\nPas de connexion Internet. Les autres réglages restent accessibles.",
    "Installiert: %s\nKeine Internetverbindung. Die anderen Einstellungen gehen trotzdem.",
    "Instalada: %s\nSin conexión a Internet. Los demás ajustes siguen disponibles.",
    "Installata: %s\nNessuna connessione a Internet. Le altre impostazioni restano disponibili."}};
inline constexpr Texto kUpdError = {{"Something went wrong: %s", "Ошибка: %s", "Une erreur est survenue : %s", "Fehler: %s", "Ha fallado: %s",
    "Errore: %s"}};
inline constexpr Texto kUpdBajando = {{"Downloading %s: %u / %u MB", "Загрузка %s: %u / %u МБ", "Téléchargement %s : %u / %u Mo",
    "Lade %s: %u / %u MB", "Descargando %s: %u / %u MB", "Scaricamento %s: %u / %u MB"}};
inline constexpr Texto kUpdInstalando = {{"Installing. Do not close the game.", "Установка. Не закрывай игру.", "Installation. Ne ferme pas le jeu.",
    "Installation. Schließ das Spiel nicht.", "Instalando. No cierres el juego.", "Installazione. Non chiudere il gioco."}};
inline constexpr Texto kUpdHecho = {{"Done. The game will close. Start it again.", "Готово. Игра закроется. Запусти её снова.",
    "Terminé. Le jeu va se fermer. Relance-le.", "Fertig. Das Spiel schließt sich. Starte es neu.",
    "Listo. El juego se cerrará. Vuelve a abrirlo.", "Fatto. Il gioco si chiuderà. Riavvialo."}};
inline constexpr Texto kUpdBoton = {{"Update", "Обновить", "Mettre à jour", "Aktualisieren", "Actualizar", "Aggiorna"}};
inline constexpr Texto kUpdSalir = {{"Close the game", "Закрыть игру", "Fermer le jeu", "Spiel schließen", "Cerrar el juego", "Chiudi il gioco"}};

// Startup screen
inline constexpr Texto kInicioTitulo = {{"STARTING V %s", "ЗАПУСК V %s", "DÉMARRAGE V %s", "START V %s", "INICIANDO V %s", "AVVIO V %s"}};
inline constexpr Texto kInicioCarga = {{"INITIALIZING...", "ИНИЦИАЛИЗАЦИЯ...", "INITIALISATION...", "INITIALISIERUNG...", "INICIALIZANDO...",
    "INIZIALIZZAZIONE..."}};
inline constexpr Texto kInicioMenu = {{"HOLD FOR SETTINGS", "УДЕРЖИВАЙ ДЛЯ НАСТРОЕК", "MAINTENIR : PARAMÈTRES", "HALTEN: EINSTELLUNGEN",
    "MANTÉN PARA AJUSTES", "TIENI PER IMPOSTAZIONI"}};
inline constexpr Texto kInicioVersion = {{"UPDATE %s AVAILABLE", "ДОСТУПНА ВЕРСИЯ %s", "VERSION %s DISPONIBLE", "VERSION %s VERFÜGBAR",
    "VERSIÓN %s DISPONIBLE", "VERSIONE %s DISPONIBILE"}};

}  // namespace rex::ui::bdmenu
