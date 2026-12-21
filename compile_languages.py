from pathlib import Path
import json
base=Path(__file__).resolve().parent
rows=[l.split('|') for l in (base/'languages.txt').read_text(encoding='utf-8-sig').splitlines()]
assert len(rows)==15 and all(len(r)==29 and all(r) for r in rows)
q=lambda v:json.dumps(v,ensure_ascii=False)
help_rows=[l.split('|') for l in (base/'kiln/help.txt').read_text(encoding='utf-8-sig').splitlines()]
assert len(help_rows)==len(rows)
for row,help_row in zip(rows,help_rows):
 assert row[0]==help_row[0] and len(help_row)==30
 row.extend(help_row[1:28])
labels='Aerial maneuver|Figure aérienne|Manovra aerea|Flugmanöver|Maniobra aérea|空中技|공중 기동|Manewr w powietrzu|Manobra aérea|Воздушный манёвр|空中特技|空中特技|Hava manevrası|Повітряний маневр|ท่าผาดโผนกลางอากาศ'.split('|')
bar='''Hide hotbar while gliding|Move flight prompts down and hide the hotbar until you land or close the glider.
Masquer la barre en vol|Abaisse les commandes et masque la barre de raccourcis jusqu’à l’atterrissage ou la fermeture du planeur.
Nascondi barra in volo|Abbassa i comandi e nasconde la barra rapida finché non atterri o chiudi il deltaplano.
Leiste im Flug ausblenden|Verschiebt die Hinweise nach unten und blendet die Schnellleiste aus, bis du landest oder den Gleiter schließt.
Ocultar barra al planear|Baja los controles y oculta la barra rápida hasta que aterrices o cierres el planeador.
滑空中はホットバーを非表示|操作ガイドを下げ、着地するかグライダーを閉じるまでホットバーを隠します。
활공 중 단축 바 숨기기|조작 안내를 아래로 옮기고 착지하거나 글라이더를 접을 때까지 단축 바를 숨깁니다.
Ukryj pasek w locie|Przenosi podpowiedzi niżej i ukrywa pasek skrótów do lądowania lub złożenia lotni.
Ocultar barra ao planar|Move os comandos para baixo e oculta a barra rápida até você pousar ou fechar o planador.
Скрывать панель в полёте|Опускает подсказки и скрывает панель быстрого доступа до посадки или закрытия планера.
滑翔时隐藏快捷栏|下移操作提示，着陆或收起滑翔翼后恢复快捷栏。
滑翔時隱藏快捷列|下移操作提示，著陸或收起滑翔翼後恢復快捷列。
Uçuşta çubuğu gizle|İpuçlarını aşağı taşır ve yere inene veya planörü kapatana kadar kısayol çubuğunu gizler.
Ховати панель у польоті|Зсуває підказки вниз і ховає панель швидкого доступу до приземлення або закриття планера.
ซ่อนแถบลัดขณะร่อน|เลื่อนคำแนะนำลงและซ่อนแถบลัดจนกว่าจะลงพื้นหรือพับเครื่องร่อน'''.splitlines()
for row,label,pair in zip(rows,labels,bar,strict=True):row.extend([label]+pair.split('|'))
height='''Height warning|Time to descend after crossing the world ceiling before emergency teleport. The game allows 2.5 seconds. Side and lower limits stay unchanged.
Alerte d’altitude|Temps pour redescendre avant la téléportation d’urgence. Le jeu accorde 2,5 s. Seule la limite supérieure est concernée.
Avviso di quota|Tempo per scendere prima del teletrasporto di emergenza. Il gioco concede 2,5 s. Vale solo per il limite superiore.
Höhenwarnung|Zeit zum Sinken vor der Notteleportation. Das Spiel gewährt 2,5 s. Gilt nur für die obere Weltgrenze.
Aviso de altura|Tiempo para bajar antes del teletransporte de emergencia. El juego da 2,5 s. Solo afecta al límite superior.
高度警告|上限を超えてから緊急転送されるまでに降下できる時間です。標準は2.5秒です。横と下の境界には影響しません。
고도 경고|높이 제한을 넘은 뒤 긴급 순간이동 전에 내려올 수 있는 시간입니다. 기본은 2.5초이며 위쪽 경계에만 적용됩니다.
Alarm wysokości|Czas na obniżenie lotu przed awaryjną teleportacją. Gra daje 2,5 s. Dotyczy tylko górnej granicy świata.
Aviso de altitude|Tempo para descer antes do teletransporte de emergência. O jogo dá 2,5 s. Só afeta o limite superior.
Высотный предел|Время на снижение до экстренной телепортации. В игре даётся 2,5 с. Только для верхней границы мира.
高度警告|超过世界高度上限后，可在紧急传送前下降的时间。游戏原设为2.5秒。其他边界不变。
高度警告|超過世界高度上限後，可在緊急傳送前下降的時間。遊戲原設為2.5秒。其他邊界不變。
Yükseklik uyarısı|Üst sınırı aşınca acil ışınlanmadan önce alçalmak için verilen süre. Oyunda 2,5 sn. Diğer sınırlar değişmez.
Межа висоти|Час на зниження до екстреної телепортації. У грі дається 2,5 с. Лише для верхньої межі світу.
เตือนความสูง|เวลาที่ให้ลดระดับก่อนวาร์ปฉุกเฉินเมื่อบินสูงเกินขอบเขตโลก ปกติเกมให้เวลา 2.5 วินาที ไม่มีผลกับขอบเขตอื่น'''.splitlines()
for row,pair in zip(rows,height,strict=True):row.extend(pair.split('|'))
for row,help_row in zip(rows,help_rows,strict=True):row.extend(help_row[28:])
limits='''Updraft limit|Turn off Unlimited updrafts to set how many you can use per glide. Guided climbs count too.|Landing circle|Show the blue circle on the ground. You can still target a landing with it hidden.
Limite d’ascendances|Désactivez les ascendances illimitées pour limiter les utilisations par vol. Les montées guidées comptent aussi.|Cercle d’atterrissage|Masquez le cercle bleu au sol sans désactiver la visée.
Limite correnti|Disattiva le correnti illimitate per limitarle per volo. Contano anche le salite guidate.|Cerchio di atterraggio|Puoi mirare anche senza il cerchio blu a terra.
Aufwindlimit|Schalte unbegrenzten Aufwind aus, um die Anzahl pro Flug zu begrenzen. Automatische Aufstiege zählen mit.|Landekreis|Auch ohne blauen Kreis am Boden kannst du ein Landeziel wählen.
Límite de impulsos|Desactiva los impulsos ilimitados para fijar el máximo por vuelo. Los ascensos guiados también cuentan.|Círculo de aterrizaje|Puedes elegir dónde aterrizar aunque ocultes el círculo azul.
上昇気流の上限|無制限をオフにして滑空ごとの回数を設定します。自動上昇も含みます。|着地点の円|地面の青い円を隠しても着地点を指定できます。
상승 기류 한도|무제한을 끄면 활공당 횟수를 정할 수 있습니다. 자동 상승도 포함됩니다.|착륙 원|파란 원을 숨겨도 착륙 지점을 지정할 수 있습니다.
Limit podmuchów|Wyłącz nielimitowane podmuchy, aby ustawić limit na lot. Automatyczne wznoszenie też się liczy.|Okrąg lądowania|Po ukryciu niebieskiego okręgu nadal możesz wybrać miejsce lądowania.
Limite de impulsos|Desative os impulsos ilimitados para definir o limite por voo. Subidas guiadas também contam.|Círculo de pouso|Você pode escolher onde pousar mesmo sem o círculo azul.
Лимит подъёмов|Отключите безлимитные подъёмы, чтобы задать предел на полёт. Автоподъёмы тоже учитываются.|Круг посадки|Даже без синего круга можно выбрать место посадки.
上升气流次数|关闭无限上升气流后，设置每次滑翔可用次数。自动爬升也会消耗次数。|着陆光圈|隐藏地面的蓝圈后仍可指定着陆点。
上升氣流次數|關閉無限上升氣流後，設定每次滑翔可用次數。自動爬升也會消耗次數。|降落光圈|隱藏地面的藍圈後仍可指定降落點。
Yükseliş sınırı|Uçuş başına sınır koymak için sınırsız yükselişi kapat. Otomatik yükselişler de sayılır.|İniş çemberi|Mavi çember gizliyken de iniş hedefi seçebilirsin.
Ліміт підйомів|Вимкніть необмежені підйоми, щоб задати ліміт на політ. Автопідйоми також враховуються.|Коло посадки|Навіть без синього кола можна вибрати місце посадки.
จำกัดการยกตัว|ปิดการยกตัวไม่จำกัดเพื่อตั้งจำนวนครั้งต่อการร่อน รวมการยกตัวอัตโนมัติด้วย|วงกลมลงจอด|ยังเลือกจุดลงจอดได้แม้ซ่อนวงกลมสีฟ้า'''.splitlines()
for row,labels in zip(rows,limits,strict=True):row.extend(labels.split('|'))
body=',\n'.join('{'+','.join(map(q,['Air Time']+r[1:]))+'}' for r in rows)
(base/'languages.h').write_text('// Generated by compile_languages.py\nconst std::string translations[][67]={\n'+body+'};\n',encoding='utf8')
(base/'kiln/Words.cs').write_text('''// Generated by compile_languages.py
namespace AirTimeControls;
internal static class Words {
    static readonly string[,] table={
'''+body+'''};
    internal static int Index(string language){
        foreach(string code in Kiln.ModLocale.LookupOrder(language)){
            switch(code.ToLowerInvariant()){
                case "zh-cn": case "zh-sg": case "zh":return 10;
                case "zh-hk": case "zh-tw":return 11;
'''+''.join('                case '+q(r[0])+':return '+str(i)+';\n' for i,r in enumerate(rows))+'''            }
        }
        return 0;
    }
    internal static string Get(int language,int index)=>table[language,index];
}
''',encoding='utf8')
