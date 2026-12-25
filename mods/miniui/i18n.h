// Langues. Nos textes suivent celle choisie dans les reglages de la box (13 langues, noms de fichiers du firmware :
// du = neerlandais, sp = espagnol, be = russe, cs = chinois traditionnel). Le francais d'origine est corrige et complete.
#pragma once
static const char *LANGS[] = { "fr", "en", "de", "it", "sp", "pt", "du", "pl", "tr", "be", "ko", "zh", "cs" };
static const QLocale::Language QLANGS[] = { QLocale::French, QLocale::English, QLocale::German, QLocale::Italian, QLocale::Spanish, QLocale::Portuguese, QLocale::Dutch,
                                            QLocale::Polish, QLocale::Turkish, QLocale::Russian, QLocale::Korean, QLocale::Chinese, QLocale::Chinese };
static int lang = 1;

// Une ligne par texte, colonnes dans l'ordre de LANGS. Le francais sert de cle.
static const char *TEXTS[] = {
"Jaune|Yellow|Gelb|Giallo|Amarillo|Amarelo|Geel|Żółty|Sarı|Жёлтый|노랑|黄色|黃色",
"Orange|Orange|Orange|Arancione|Naranja|Laranja|Oranje|Pomarańczowy|Turuncu|Оранжевый|주황|橙色|橙色",
"Rouge|Red|Rot|Rosso|Rojo|Vermelho|Rood|Czerwony|Kırmızı|Красный|빨강|红色|紅色",
"Bleu|Blue|Blau|Blu|Azul|Azul|Blauw|Niebieski|Mavi|Синий|파랑|蓝色|藍色",
"Vert|Green|Grün|Verde|Verde|Verde|Groen|Zielony|Yeşil|Зелёный|초록|绿色|綠色",
"Blanc|White|Weiß|Bianco|Blanco|Branco|Wit|Biały|Beyaz|Белый|흰색|白色|白色",
"Bleu MINI|MINI blue|MINI-Blau|Blu MINI|Azul MINI|Azul MINI|MINI-blauw|Błękit MINI|MINI mavisi|Синий MINI|MINI 블루|MINI 蓝|MINI 藍",
"Vert anglais|British green|British Green|Verde inglese|Verde inglés|Verde inglês|Brits groen|Brytyjska zieleń|İngiliz yeşili|Британский зелёный|브리티시 그린|英伦绿|英倫綠",
"Violet|Purple|Violett|Viola|Violeta|Violeta|Paars|Fioletowy|Mor|Фиолетовый|보라|紫色|紫色",
"Nuit|Night|Nacht|Notte|Noche|Noite|Nacht|Noc|Gece|Ночь|야간|夜间|夜間",
"Ma MINI|My MINI|Mein MINI|La mia MINI|Mi MINI|O meu MINI|Mijn MINI|Moje MINI|MINI'm|Мой MINI|내 MINI|我的 MINI|我的 MINI",
"Sans fil|Wireless|Kabellos|Senza fili|Inalámbrico|Sem fios|Draadloos|Bezprzewodowo|Kablosuz|Без провода|무선|无线|無線",
"Musique|Music|Musik|Musica|Música|Música|Muziek|Muzyka|Müzik|Музыка|음악|音乐|音樂",
"Téléphone|Phone|Telefon|Telefono|Teléfono|Telefone|Telefoon|Telefon|Telefon|Телефон|전화|电话|電話",
"Caméra|Camera|Kamera|Telecamera|Cámara|Câmara|Camera|Kamera|Kamera|Камера|카메라|摄像头|攝影機",
"Écran MINI|MINI screen|MINI-Anzeige|Schermo MINI|Pantalla MINI|Ecrã MINI|MINI-scherm|Ekran MINI|MINI ekranı|Экран MINI|MINI 화면|MINI 屏幕|MINI 螢幕",
"Système d'origine|Factory system|Originalsystem|Sistema originale|Sistema original|Sistema original|Origineel systeem|System fabryczny|Orijinal sistem|Штатная система|순정 시스템|原车系统|原車系統",
"Réglages|Settings|Einstellungen|Impostazioni|Ajustes|Definições|Instellingen|Ustawienia|Ayarlar|Настройки|설정|设置|設定",
"Recopie d'écran|Screen mirroring|Bildschirmsync.|Duplica schermo|Duplicar pantalla|Espelhar ecrã|Scherm delen|Klonowanie ekranu|Ekran yansıtma|Повтор экрана|화면 미러링|屏幕镜像|螢幕鏡像",
"Média|Media|Medien|Media|Medios|Média|Media|Media|Medya|Медиа|미디어|媒体|媒體",
"Com|Com|Kom|Com|Com|Com|Com|Kom|İletişim|Связь|통신|通讯|通訊",
"Adaptation à l'écran MINI|MINI screen adaptation|Anpassung an MINI-Anzeige|Adatta allo schermo MINI|Adaptar a pantalla MINI|Adaptar ao ecrã MINI|Aanpassen aan MINI-scherm|Dopasuj do ekranu MINI|MINI ekranına uyarla|Адаптация к экрану MINI|MINI 화면 맞춤|适配 MINI 屏幕|適配 MINI 螢幕",
"Pavé tactile MINI|MINI touchpad|MINI-Touchpad|Touchpad MINI|Panel táctil MINI|Touchpad MINI|MINI-touchpad|Touchpad MINI|MINI dokunmatik yüzey|Тачпад MINI|MINI 터치패드|MINI 触摸板|MINI 觸控板",
"CarPlay : volume à la molette|CarPlay: volume with knob|CarPlay: Lautstärke per Regler|CarPlay: volume con manopola|CarPlay: volumen con mando|CarPlay: volume no botão|CarPlay: volume met draaiknop|CarPlay: głośność pokrętłem|CarPlay: ses düğmeyle|CarPlay: громкость ручкой|CarPlay: 노브로 음량 조절|CarPlay：旋钮调音量|CarPlay：旋鈕調音量",
"CarPlay : limiter à 30 images/s|CarPlay: limit to 30 fps|CarPlay: auf 30 fps begrenzen|CarPlay: limita a 30 fps|CarPlay: limitar a 30 fps|CarPlay: limitar a 30 fps|CarPlay: max. 30 fps|CarPlay: limit 30 kl./s|CarPlay: 30 fps sınırı|CarPlay: не более 30 к/с|CarPlay: 30fps 제한|CarPlay：限制 30 帧/秒|CarPlay：限制 30 幀/秒",
"Rétroéclairage automatique|Automatic backlight|Automatische Beleuchtung|Retroilluminazione auto|Retroiluminación automática|Retroiluminação automática|Automatische verlichting|Automatyczne podświetlenie|Otomatik arka ışık|Автояркость подсветки|자동 백라이트|自动背光|自動背光",
"Alerte d'erreur CAN|CAN error warning|CAN-Fehlerwarnung|Avviso errore CAN|Aviso de error CAN|Aviso de erro CAN|CAN-foutmelding|Ostrzeżenie o błędzie CAN|CAN hata uyarısı|Предупреждение об ошибке CAN|CAN 오류 경고|CAN 错误提示|CAN 錯誤提示",
"Oui|Yes|Ja|Sì|Sí|Sim|Ja|Tak|Evet|Да|예|是|是",
"Non|No|Nein|No|No|Não|Nee|Nie|Hayır|Нет|아니요|否|否",
"Couleur d'accent|Accent colour|Akzentfarbe|Colore di accento|Color de acento|Cor de destaque|Accentkleur|Kolor akcentu|Vurgu rengi|Акцентный цвет|강조 색상|强调色|強調色",
"Fond|Background|Hintergrund|Sfondo|Fondo|Fundo|Achtergrond|Tło|Arka plan|Фон|배경|背景|背景",
"Photo de la voiture|Car photo|Foto des Autos|Foto dell'auto|Foto del coche|Foto do carro|Foto van de auto|Zdjęcie auta|Araç fotoğrafı|Фото автомобиля|차량 사진|车辆照片|車輛照片",
"la tienne|yours|eigenes|la tua|la tuya|a tua|eigen foto|własne|sizinki|ваше|내 사진|自定义|自訂",
"générique, importer d'une clé USB|generic, import from USB stick|Standard, von USB-Stick laden|generica, importa da USB|genérica, importar de USB|genérica, importar de USB|standaard, importeer via USB|domyślne, wczytaj z USB|varsayılan, USB'den al|стандартное, загрузить с USB|기본, USB에서 가져오기|默认，从 U 盘导入|預設，從隨身碟匯入",
"Horloge 24 h|24-hour clock|24-Stunden-Uhr|Orologio 24 ore|Reloj de 24 h|Relógio de 24 h|24-uursklok|Zegar 24-godzinny|24 saat biçimi|24-часовой формат|24시간제|24 小时制|24 小時制",
"Animations|Animations|Animationen|Animazioni|Animaciones|Animações|Animaties|Animacje|Animasyonlar|Анимация|애니메이션|动画|動畫",
"Tuiles de l'accueil|Home tiles|Startseiten-Kacheln|Riquadri della home|Mosaicos de inicio|Mosaicos do início|Tegels op startscherm|Kafelki ekranu głównego|Ana ekran kutuları|Плитки главного экрана|홈 타일|主页磁贴|主頁圖磚",
"%1 affichées|%1 shown|%1 sichtbar|%1 visibili|%1 visibles|%1 visíveis|%1 zichtbaar|widoczne: %1|%1 görünür|показано: %1|%1개 표시|显示 %1 个|顯示 %1 個",
"Forme du cadran|Dial shape|Form des Rundinstruments|Forma del quadrante|Forma del cuadrante|Forma do mostrador|Vorm van de klok|Kształt tarczy|Gösterge şekli|Форма циферблата|계기판 모양|表盘形状|錶盤形狀",
"Scrap : marges de tout l'écran|Scrap: margins of whole screen|Scrap: Ränder des Bildschirms|Scrap: margini dello schermo|Scrap: márgenes de pantalla|Scrap: margens do ecrã|Scrap: marges van het scherm|Scrap: marginesy ekranu|Scrap: tüm ekran kenarları|Scrap: поля всего экрана|Scrap: 전체 화면 여백|Scrap：整屏边距|Scrap：全螢幕邊距",
"Caméra de recul|Reversing camera|Rückfahrkamera|Telecamera posteriore|Cámara trasera|Câmara traseira|Achteruitrijcamera|Kamera cofania|Geri görüş kamerası|Камера заднего вида|후방 카메라|倒车影像|倒車影像",
"Options cachées de la box|Hidden box options|Versteckte Box-Optionen|Opzioni nascoste del box|Opciones ocultas de la caja|Opções ocultas da caixa|Verborgen box-opties|Ukryte opcje boxa|Kutunun gizli seçenekleri|Скрытые параметры блока|박스 숨은 옵션|盒子隐藏选项|盒子隱藏選項",
"Réglages d'origine de la box|Original box settings|Originale Box-Einstellungen|Impostazioni originali del box|Ajustes originales de la caja|Definições originais da caixa|Originele box-instellingen|Oryginalne ustawienia boxa|Kutunun orijinal ayarları|Исходные настройки блока|박스 기본 설정|盒子原始设置|盒子原始設定",
"À propos|About|Info|Informazioni|Acerca de|Acerca de|Over|Informacje|Hakkında|О системе|정보|关于|關於",
"▲ déplacer ▼|▲ move ▼|▲ verschieben ▼|▲ sposta ▼|▲ mover ▼|▲ mover ▼|▲ verplaatsen ▼|▲ przesuń ▼|▲ taşı ▼|▲ переместить ▼|▲ 이동 ▼|▲ 移动 ▼|▲ 移動 ▼",
"Affichée|Shown|Sichtbar|Visibile|Visible|Visível|Zichtbaar|Widoczny|Görünür|Показана|표시|显示|顯示",
"Masquée|Hidden|Ausgeblendet|Nascosto|Oculto|Oculto|Verborgen|Ukryty|Gizli|Скрыта|숨김|隐藏|隱藏",
"Largeur visible|Visible width|Sichtbare Breite|Larghezza visibile|Ancho visible|Largura visível|Zichtbare breedte|Widoczna szerokość|Görünür genişlik|Видимая ширина|보이는 너비|可见宽度|可見寬度",
"Hauteur visible|Visible height|Sichtbare Höhe|Altezza visibile|Alto visible|Altura visível|Zichtbare hoogte|Widoczna wysokość|Görünür yükseklik|Видимая высота|보이는 높이|可见高度|可見高度",
"Marge de sécurité|Safety margin|Sicherheitsabstand|Margine di sicurezza|Margen de seguridad|Margem de segurança|Veiligheidsmarge|Margines bezpieczeństwa|Güvenlik payı|Запас по краям|안전 여백|安全边距|安全邊距",
"Valeurs d'origine|Default values|Standardwerte|Valori predefiniti|Valores por defecto|Valores predefinidos|Standaardwaarden|Wartości domyślne|Varsayılan değerler|Значения по умолчанию|기본값|默认值|預設值",
"Trajectoire dynamique|Dynamic guide lines|Dynamische Hilfslinien|Traiettoria dinamica|Trayectoria dinámica|Trajetória dinâmica|Dynamische hulplijnen|Dynamiczne linie toru|Dinamik kılavuz çizgiler|Динамическая траектория|동적 주차 가이드|动态轨迹线|動態軌跡線",
"Radars|Parking sensors|Parksensoren|Sensori di parcheggio|Sensores de aparcamiento|Sensores de estacionamento|Parkeersensoren|Czujniki parkowania|Park sensörleri|Парковочные датчики|주차 센서|停车雷达|停車雷達",
"Radars avant|Front sensors|Sensoren vorne|Sensori anteriori|Sensores delanteros|Sensores dianteiros|Sensoren voor|Czujniki przednie|Ön sensörler|Передние датчики|전방 센서|前雷达|前雷達",
"Hauteur des guides|Guide height|Höhe der Hilfslinien|Altezza delle guide|Altura de las guías|Altura das guias|Hoogte van hulplijnen|Wysokość linii|Çizgi yüksekliği|Высота линий|가이드 높이|辅助线高度|輔助線高度",
"Image en plein écran|Full-screen image|Bild im Vollbild|Immagine a tutto schermo|Imagen a pantalla completa|Imagem em ecrã inteiro|Beeld op volledig scherm|Obraz pełnoekranowy|Tam ekran görüntü|Изображение на весь экран|전체 화면 영상|全屏图像|全螢幕影像",
"Gauche|Left|Links|Sinistra|Izquierda|Esquerda|Links|Lewo|Sol|Слева|왼쪽|左|左",
"Haut|Top|Oben|Alto|Arriba|Cima|Boven|Góra|Üst|Сверху|위|上|上",
"Droite|Right|Rechts|Destra|Derecha|Direita|Rechts|Prawo|Sağ|Справа|오른쪽|右|右",
"Bas|Bottom|Unten|Basso|Abajo|Baixo|Onder|Dół|Alt|Снизу|아래|下|下",
"Tout remettre à zéro|Reset all to zero|Alles auf null setzen|Azzera tutto|Poner todo a cero|Repor tudo a zero|Alles op nul zetten|Wyzeruj wszystko|Tümünü sıfırla|Сбросить всё в ноль|모두 0으로|全部归零|全部歸零",
"Garder ces marges|Keep these margins|Diese Ränder behalten|Mantieni questi margini|Conservar estos márgenes|Manter estas margens|Deze marges behouden|Zachowaj te marginesy|Bu kenarları koru|Сохранить эти поля|이 여백 유지|保留这些边距|保留這些邊距",
"retour auto dans %1 s|auto undo in %1 s|zurück in %1 s|ripristino tra %1 s|se revierte en %1 s|reverte em %1 s|terug over %1 s|powrót za %1 s|%1 sn sonra geri|отмена через %1 с|%1초 후 복원|%1 秒后还原|%1 秒後還原",
"photo importée|photo imported|Foto importiert|foto importata|foto importada|foto importada|foto geïmporteerd|zdjęcie wczytane|fotoğraf alındı|фото загружено|사진 가져옴|照片已导入|照片已匯入",
"enregistrement impossible|could not save|Speichern nicht möglich|salvataggio non riuscito|no se pudo guardar|não foi possível guardar|opslaan mislukt|nie można zapisać|kaydedilemedi|не удалось сохранить|저장할 수 없음|无法保存|無法儲存",
"voiture.png ou .jpg introuvable sur la clé|no voiture.png or .jpg on the stick|voiture.png/.jpg nicht gefunden|voiture.png o .jpg non trovato|no hay voiture.png ni .jpg|voiture.png ou .jpg não encontrado|geen voiture.png of .jpg op USB|brak voiture.png lub .jpg|voiture.png veya .jpg bulunamadı|нет voiture.png или .jpg|voiture.png/.jpg 파일 없음|未找到 voiture.png 或 .jpg|找不到 voiture.png 或 .jpg",
"appui : afficher · gauche/droite : déplacer|press: show · left/right: move|Drücken: zeigen · links/rechts: verschieben|premi: mostra · sin./destra: sposta|pulsar: mostrar · izq./der.: mover|premir: mostrar · esq./dir.: mover|druk: tonen · links/rechts: verplaatsen|naciśnij: pokaż · lewo/prawo: przesuń|bas: göster · sol/sağ: taşı|нажать: показать · влево/вправо: сдвиг|누르기: 표시 · 좌/우: 이동|按下：显示 · 左/右：移动|按下：顯示 · 左/右：移動",
"Trait jaune : à caler au bord du compteur. Pointillés : limite des menus.|Yellow line: match the edge of the dial. Dotted line: menu limit.|Gelbe Linie: am Instrumentenrand ausrichten. Gepunktet: Menügrenze.|Linea gialla: allinea al bordo del quadrante. Tratteggio: limite dei menu.|Línea amarilla: ajustar al borde del cuadrante. Puntos: límite de los menús.|Linha amarela: alinhar com a borda do mostrador. Tracejado: limite dos menus.|Gele lijn: op de rand van de klok zetten. Stippellijn: menugrens.|Żółta linia: ustaw na krawędzi tarczy. Kropki: granica menu.|Sarı çizgi: gösterge kenarına hizala. Noktalı: menü sınırı.|Жёлтая линия: по краю циферблата. Пунктир: граница меню.|노란 선: 계기판 가장자리에 맞추기. 점선: 메뉴 한계.|黄线：对齐表盘边缘。虚线：菜单边界。|黃線：對齊錶盤邊緣。虛線：選單邊界。",
"Scrap de tout l'écran|Whole-screen scrap|Scrap Gesamtbild|Scrap schermo intero|Scrap de pantalla|Scrap do ecrã|Scrap hele scherm|Scrap całego ekranu|Tüm ekran Scrap|Scrap всего экрана|전체 화면 Scrap|整屏 Scrap|全螢幕 Scrap",
"limitées à cette interface|this interface only|nur diese Oberfläche|solo questa interfaccia|solo esta interfaz|só nesta interface|alleen deze interface|tylko ten interfejs|yalnızca bu arayüz|только этот интерфейс|이 화면에만 적용|仅限本界面|僅限本介面",
"Options cachées|Hidden options|Versteckte Optionen|Opzioni nascoste|Opciones ocultas|Opções ocultas|Verborgen opties|Ukryte opcje|Gizli seçenekler|Скрытые параметры|숨은 옵션|隐藏选项|隱藏選項",
"effet après redémarrage de la box|applies after a box restart|wirkt nach Neustart der Box|attivo dopo il riavvio|efecto tras reiniciar la caja|efeito após reiniciar a caixa|actief na herstart van de box|działa po restarcie boxa|yeniden başlatınca geçerli|после перезапуска блока|박스 재시작 후 적용|重启盒子后生效|重新啟動盒子後生效",
"Eau moteur|Coolant|Kühlwasser|Acqua motore|Refrigerante|Água motor|Koelwater|Płyn chłodz.|Su sıcaklığı|Охл. жидк.|냉각수|水温|水溫",
"Extérieur|Outside|Außen|Esterno|Exterior|Exterior|Buiten|Na zewnątrz|Dış|Снаружи|외기|车外|車外",
"Carburant|Fuel|Kraftstoff|Carburante|Combustible|Combustível|Brandstof|Paliwo|Yakıt|Топливо|연료|燃油|燃油",
"Autonomie|Range|Reichweite|Autonomia|Autonomía|Autonomia|Actieradius|Zasięg|Menzil|Запас хода|주행 가능|续航|續航",
"Batterie|Battery|Batterie|Batteria|Batería|Bateria|Accu|Akumulator|Akü|Аккумулятор|배터리|电瓶|電瓶",
"tr/min|rpm|U/min|giri/min|rpm|rpm|tpm|obr/min|dev/dk|об/мин|rpm|转/分|轉/分",
"La voiture n'envoie aucune donnée exploitable à la box.|The car sends no usable data to the box.|Das Auto sendet keine nutzbaren Daten an die Box.|L'auto non invia dati utilizzabili al box.|El coche no envía datos utilizables a la caja.|O carro não envia dados utilizáveis à caixa.|De auto stuurt geen bruikbare gegevens naar de box.|Auto nie wysyła użytecznych danych do boxa.|Araç kutuya kullanılabilir veri göndermiyor.|Автомобиль не передаёт пригодных данных.|차량에서 사용할 수 있는 데이터가 없습니다.|车辆未向盒子发送可用数据。|車輛未向盒子傳送可用資料。",
"Conversions BMW série E, à comparer au compteur.|BMW E-series conversions, compare with the gauges.|BMW-E-Baureihe-Umrechnung, mit Instrumenten vergleichen.|Conversioni BMW serie E, da confrontare con gli strumenti.|Conversiones BMW serie E, comparar con el cuadro.|Conversões BMW série E, comparar com o painel.|Omrekening BMW E-serie, vergelijk met de meters.|Przeliczniki BMW serii E, porównaj ze wskaźnikami.|BMW E serisi dönüşümleri, göstergeyle karşılaştırın.|Пересчёт BMW серии E, сверьте с приборами.|BMW E 시리즈 환산값, 계기판과 비교하세요.|按宝马 E 系换算，请与仪表核对。|按 BMW E 系換算，請與儀表核對。",
"miniui, interface alternative pour BR551|miniui, alternative interface for BR551|miniui, alternative Oberfläche für BR551|miniui, interfaccia alternativa per BR551|miniui, interfaz alternativa para BR551|miniui, interface alternativa para BR551|miniui, alternatieve interface voor BR551|miniui, alternatywny interfejs dla BR551|miniui, BR551 için alternatif arayüz|miniui, альтернативный интерфейс для BR551|miniui, BR551용 대체 인터페이스|miniui，BR551 替代界面|miniui，BR551 替代介面",
"Base : firmware d'origine, applications inchangées|Base: original firmware, apps unchanged|Basis: Original-Firmware, Apps unverändert|Base: firmware originale, app invariate|Base: firmware original, apps sin cambios|Base: firmware original, apps inalteradas|Basis: originele firmware, apps ongewijzigd|Baza: oryginalny firmware, aplikacje bez zmian|Temel: orijinal yazılım, uygulamalar aynı|Основа: исходная прошивка, приложения те же|기반: 순정 펌웨어, 앱 변경 없음|基于原厂固件，应用未改动|基於原廠韌體，應用未更動",
"En cas de plantage, l'interface d'origine reprend la main|If it crashes, the original interface takes over|Bei Absturz übernimmt die Originaloberfläche|In caso di errore torna l'interfaccia originale|Si falla, vuelve la interfaz original|Se falhar, volta a interface original|Bij een crash neemt de originele interface het over|Po awarii wraca oryginalny interfejs|Çökerse orijinal arayüz devreye girer|При сбое включится исходный интерфейс|오류 시 순정 화면으로 전환|崩溃时自动切回原厂界面|當機時自動切回原廠介面",
"Appui : interface d'origine au prochain démarrage|Press: original interface at next start|Drücken: Originaloberfläche beim nächsten Start|Premi: interfaccia originale al prossimo avvio|Pulsar: interfaz original en el próximo arranque|Premir: interface original no próximo arranque|Druk: originele interface bij volgende start|Naciśnij: oryginalny interfejs przy następnym starcie|Bas: sonraki açılışta orijinal arayüz|Нажать: исходный интерфейс при следующем запуске|누르기: 다음 시작 시 순정 화면|按下：下次启动使用原厂界面|按下：下次啟動使用原廠介面",
"✓ Prochain démarrage : interface d'origine|✓ Next start: original interface|✓ Nächster Start: Originaloberfläche|✓ Prossimo avvio: interfaccia originale|✓ Próximo arranque: interfaz original|✓ Próximo arranque: interface original|✓ Volgende start: originele interface|✓ Następny start: oryginalny interfejs|✓ Sonraki açılış: orijinal arayüz|✓ Следующий запуск: исходный интерфейс|✓ 다음 시작: 순정 화면|✓ 下次启动：原厂界面|✓ 下次啟動：原廠介面",
};

#include "francais.h"

static QString T(const char *fr) {
    static QHash<QByteArray, QStringList> table;
    if (table.isEmpty()) for (int i = 0; i < COUNT(TEXTS); i++) { const QStringList c = QString::fromUtf8(TEXTS[i]).split('|'); table.insert(c[0].toUtf8(), c); }
    const QStringList c = table.value(fr); return lang < c.size() ? c[lang] : QString::fromUtf8(fr);
}
static QLocale uiLocale() { return lang == 12 ? QLocale(QLocale::Chinese, QLocale::Taiwan) : QLocale(QLANGS[lang]); }
static QString number(double v, int dec) { QString s = QString::number(v, 'f', dec); return lang == 1 || lang >= 10 ? s : s.replace('.', ','); }
static QString upper(QString s) { if (lang == 8) s.replace('i', QChar(0x130)); return s.toUpper(); }

// Pose par-dessus la traduction d'origine : ne repond que pour le francais, et seulement aux textes corriges.
struct French : QTranslator {
    QHash<QByteArray, QString> t;
    French() { for (int i = 0; i < COUNT(FRENCH); i++) t.insert(FRENCH[i][0], QString::fromUtf8(FRENCH[i][1])); }
    bool isEmpty() const { return false; }
    QString translate(const char *, const char *source, const char *, int) const { return lang == 0 && source ? t.value(QByteArray::fromRawData(source, strlen(source))) : QString(); }
};
