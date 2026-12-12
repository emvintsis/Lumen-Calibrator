#include "i18n.h"

#include <stdlib.h>
#include <string.h>

static const char *const EN[S_COUNT] = {
    [S_LANG_NAME] = "English",
    [S_TAGLINE] = "HDR CALIBRATION",
    [S_SELECT_TITLE] = "Choose a display",
    [S_SELECT_SUBTITLE] = "Each display is checked for HDR support before calibration.",
    [S_NO_DISPLAY] = "No display found.",
    [S_BADGE_ON] = "HDR ON",
    [S_BADGE_OFF] = "HDR OFF",
    [S_BADGE_SDR] = "SDR ONLY",
    [S_BADGE_UNKNOWN] = "UNKNOWN",
    [S_ADV_READY_T] = "Ready to calibrate",
    [S_ADV_READY_B] = "HDR is on for this display. Press Enter to start.",
    [S_ADV_OFF_T] = "This display supports HDR, but it is turned off",
    [S_ADV_OFF_B] = "On Hyprland, add  cm = hdr  and  bitdepth = 10  to this monitor's rule. "
                    "The list refreshes on its own once HDR is on.",
    [S_ADV_SDR_T] = "No HDR support",
    [S_ADV_SDR_B] = "The display's EDID does not advertise HDR10 (SMPTE ST 2084), so it cannot be calibrated here.",
    [S_ADV_UNK_T] = "HDR support unknown",
    [S_ADV_UNK_B] = "This display's EDID could not be read and the compositor reports HDR as off.",
    [S_EDID_NONE] = "No EDID available for this output",
    [S_EDID_NO_HDR] = "No HDR metadata in EDID",
    [S_EDID_PEAK] = "%s nits peak",
    [S_KEY_CHOOSE] = "Choose display",
    [S_KEY_CALIBRATE] = "Calibrate",
    [S_KEY_RESCAN] = "Rescan",
    [S_KEY_FULLSCREEN] = "Fullscreen",
    [S_KEY_QUIT] = "Quit",
    [S_KEY_LANGUAGE] = "Language",
    [S_KEY_ADJUST] = "Adjust",
    [S_KEY_FINE] = "Fine",
    [S_KEY_NEXT] = "Next",
    [S_KEY_BACK] = "Back",
    [S_KEY_RESET] = "Reset",
    [S_KEY_HIDE] = "Hide",
    [S_KEY_SAVE] = "Save file",
    [S_KEY_COPY] = "Copy",
    [S_KEY_FORMAT] = "Switch format",
    [S_KEY_CHOOSE_DISPLAY] = "Choose a display",
    [S_STEP_PEAK] = "Peak brightness",
    [S_STEP_FULL] = "Full-screen brightness",
    [S_STEP_BLACK] = "Black level",
    [S_STEP_SDR] = "SDR white",
    [S_INSTR_PEAK] = "Lower the value until the checkerboard in the bright square shows, "
                     "then raise it until the checkerboard just disappears.",
    [S_INSTR_FULL] = "Same test with the whole screen bright. Raise the value until the checkerboard just disappears.",
    [S_INSTR_BLACK] = "Best in a dark room. Lower the value until the checkerboard just disappears into black.",
    [S_INSTR_SDR] = "Choose the white you find comfortable for documents and web pages: "
                    "regular apps will be this bright.",
    [S_STEP_OF] = "STEP %d OF %d",
    [S_NITS] = "nits",
    [S_DONE_LABEL] = "CALIBRATION COMPLETE",
    [S_DONE_TITLE] = "Your HDR settings",
    [S_DONE_MERGE] = "merge these keys into the monitor's existing rule",
    [S_TILE_PEAK] = "PEAK",
    [S_TILE_FULL] = "FULL SCREEN",
    [S_TILE_BLACK] = "BLACK",
    [S_TILE_SDR] = "SDR WHITE",
    [S_WAIT_BADGE] = "WAITING FOR HDR",
    [S_WAIT_TITLE] = "HDR is off on %s",
    [S_WAIT_BODY] = "The window is not on an HDR output. Turn HDR on in your compositor "
                    "(Hyprland: cm = hdr, bitdepth = 10): the test resumes by itself.",
    [S_THIS_DISPLAY] = "this display",
    [S_ST_NOT_ACTIVE] = "HDR is not active on this display: see the note below the list.",
    [S_ST_RESCANNED] = "Displays rescanned.",
    [S_ST_COPIED] = "Copied to the clipboard.",
    [S_ST_COPY_FAIL] = "Copy failed: is wl-clipboard installed?",
    [S_ST_SAVED] = "Saved to %s",
    [S_ST_SAVE_FAIL] = "Could not write the result file.",
};

static const char *const FR[S_COUNT] = {
    [S_LANG_NAME] = "Français",
    [S_TAGLINE] = "CALIBRATION HDR",
    [S_SELECT_TITLE] = "Choisissez un écran",
    [S_SELECT_SUBTITLE] = "La compatibilité HDR de chaque écran est vérifiée avant la calibration.",
    [S_NO_DISPLAY] = "Aucun écran trouvé.",
    [S_BADGE_ON] = "HDR ACTIF",
    [S_BADGE_OFF] = "HDR DÉSACTIVÉ",
    [S_BADGE_SDR] = "SDR UNIQUEMENT",
    [S_BADGE_UNKNOWN] = "INCONNU",
    [S_ADV_READY_T] = "Prêt pour la calibration",
    [S_ADV_READY_B] = "Le HDR est actif sur cet écran. Appuyez sur Entrée pour commencer.",
    [S_ADV_OFF_T] = "Cet écran gère le HDR, mais il est désactivé",
    [S_ADV_OFF_B] = "Sous Hyprland, ajoutez  cm = hdr  et  bitdepth = 10  à la règle de cet écran. "
                    "La liste se met à jour toute seule une fois le HDR activé.",
    [S_ADV_SDR_T] = "Pas de prise en charge du HDR",
    [S_ADV_SDR_B] = "L'EDID de cet écran n'annonce pas le HDR10 (SMPTE ST 2084) : il ne peut pas être calibré ici.",
    [S_ADV_UNK_T] = "Compatibilité HDR inconnue",
    [S_ADV_UNK_B] = "L'EDID de cet écran est illisible et le compositeur indique que le HDR est désactivé.",
    [S_EDID_NONE] = "Aucun EDID disponible pour cette sortie",
    [S_EDID_NO_HDR] = "Aucune métadonnée HDR dans l'EDID",
    [S_EDID_PEAK] = "pic à %s nits",
    [S_KEY_CHOOSE] = "Choisir l'écran",
    [S_KEY_CALIBRATE] = "Calibrer",
    [S_KEY_RESCAN] = "Actualiser",
    [S_KEY_FULLSCREEN] = "Plein écran",
    [S_KEY_QUIT] = "Quitter",
    [S_KEY_LANGUAGE] = "Langue",
    [S_KEY_ADJUST] = "Régler",
    [S_KEY_FINE] = "Précis",
    [S_KEY_NEXT] = "Suivant",
    [S_KEY_BACK] = "Retour",
    [S_KEY_RESET] = "Réinitialiser",
    [S_KEY_HIDE] = "Masquer",
    [S_KEY_SAVE] = "Enregistrer",
    [S_KEY_COPY] = "Copier",
    [S_KEY_FORMAT] = "Changer de format",
    [S_KEY_CHOOSE_DISPLAY] = "Choisir un écran",
    [S_STEP_PEAK] = "Luminosité de crête",
    [S_STEP_FULL] = "Luminosité plein écran",
    [S_STEP_BLACK] = "Niveau de noir",
    [S_STEP_SDR] = "Blanc SDR",
    [S_INSTR_PEAK] = "Baissez la valeur jusqu'à voir le damier dans le carré lumineux, "
                     "puis montez-la jusqu'à ce qu'il disparaisse tout juste.",
    [S_INSTR_FULL] = "Même test avec tout l'écran lumineux. Montez la valeur jusqu'à ce que le damier disparaisse tout juste.",
    [S_INSTR_BLACK] = "De préférence dans une pièce sombre. Baissez la valeur jusqu'à ce que le damier "
                      "se fonde tout juste dans le noir.",
    [S_INSTR_SDR] = "Choisissez un blanc confortable pour les documents et les pages web : "
                    "les applications classiques auront cette luminosité.",
    [S_STEP_OF] = "ÉTAPE %d SUR %d",
    [S_NITS] = "nits",
    [S_DONE_LABEL] = "CALIBRATION TERMINÉE",
    [S_DONE_TITLE] = "Vos réglages HDR",
    [S_DONE_MERGE] = "ajoutez ces clés à la règle existante de l'écran",
    [S_TILE_PEAK] = "CRÊTE",
    [S_TILE_FULL] = "PLEIN ÉCRAN",
    [S_TILE_BLACK] = "NOIR",
    [S_TILE_SDR] = "BLANC SDR",
    [S_WAIT_BADGE] = "EN ATTENTE DU HDR",
    [S_WAIT_TITLE] = "Le HDR est désactivé sur %s",
    [S_WAIT_BODY] = "La fenêtre n'est pas sur une sortie HDR. Activez le HDR dans votre compositeur "
                    "(Hyprland : cm = hdr, bitdepth = 10) : le test reprendra de lui-même.",
    [S_THIS_DISPLAY] = "cet écran",
    [S_ST_NOT_ACTIVE] = "Le HDR n'est pas actif sur cet écran : voir la note sous la liste.",
    [S_ST_RESCANNED] = "Écrans actualisés.",
    [S_ST_COPIED] = "Copié dans le presse-papiers.",
    [S_ST_COPY_FAIL] = "Échec de la copie : wl-clipboard est-il installé ?",
    [S_ST_SAVED] = "Enregistré dans %s",
    [S_ST_SAVE_FAIL] = "Impossible d'écrire le fichier de résultat.",
};

static const char *const ES[S_COUNT] = {
    [S_LANG_NAME] = "Español",
    [S_TAGLINE] = "CALIBRACIÓN HDR",
    [S_SELECT_TITLE] = "Elige una pantalla",
    [S_SELECT_SUBTITLE] = "Se comprueba la compatibilidad HDR de cada pantalla antes de calibrar.",
    [S_NO_DISPLAY] = "No se encontró ninguna pantalla.",
    [S_BADGE_ON] = "HDR ACTIVO",
    [S_BADGE_OFF] = "HDR DESACTIVADO",
    [S_BADGE_SDR] = "SOLO SDR",
    [S_BADGE_UNKNOWN] = "DESCONOCIDO",
    [S_ADV_READY_T] = "Lista para calibrar",
    [S_ADV_READY_B] = "El HDR está activo en esta pantalla. Pulsa Enter para empezar.",
    [S_ADV_OFF_T] = "Esta pantalla admite HDR, pero está desactivado",
    [S_ADV_OFF_B] = "En Hyprland, añade  cm = hdr  y  bitdepth = 10  a la regla de este monitor. "
                    "La lista se actualiza sola cuando el HDR se activa.",
    [S_ADV_SDR_T] = "Sin compatibilidad HDR",
    [S_ADV_SDR_B] = "El EDID de la pantalla no anuncia HDR10 (SMPTE ST 2084), así que no se puede calibrar aquí.",
    [S_ADV_UNK_T] = "Compatibilidad HDR desconocida",
    [S_ADV_UNK_B] = "No se pudo leer el EDID de esta pantalla y el compositor indica que el HDR está desactivado.",
    [S_EDID_NONE] = "No hay EDID disponible para esta salida",
    [S_EDID_NO_HDR] = "Sin metadatos HDR en el EDID",
    [S_EDID_PEAK] = "pico de %s nits",
    [S_KEY_CHOOSE] = "Elegir pantalla",
    [S_KEY_CALIBRATE] = "Calibrar",
    [S_KEY_RESCAN] = "Volver a buscar",
    [S_KEY_FULLSCREEN] = "Pantalla completa",
    [S_KEY_QUIT] = "Salir",
    [S_KEY_LANGUAGE] = "Idioma",
    [S_KEY_ADJUST] = "Ajustar",
    [S_KEY_FINE] = "Fino",
    [S_KEY_NEXT] = "Siguiente",
    [S_KEY_BACK] = "Atrás",
    [S_KEY_RESET] = "Restablecer",
    [S_KEY_HIDE] = "Ocultar",
    [S_KEY_SAVE] = "Guardar",
    [S_KEY_COPY] = "Copiar",
    [S_KEY_FORMAT] = "Cambiar formato",
    [S_KEY_CHOOSE_DISPLAY] = "Elegir una pantalla",
    [S_STEP_PEAK] = "Brillo máximo",
    [S_STEP_FULL] = "Brillo a pantalla completa",
    [S_STEP_BLACK] = "Nivel de negro",
    [S_STEP_SDR] = "Blanco SDR",
    [S_INSTR_PEAK] = "Baja el valor hasta que aparezca el tablero en el cuadrado brillante "
                     "y luego súbelo hasta que el tablero apenas desaparezca.",
    [S_INSTR_FULL] = "La misma prueba con toda la pantalla brillante. Sube el valor hasta que el tablero apenas desaparezca.",
    [S_INSTR_BLACK] = "Mejor en una habitación oscura. Baja el valor hasta que el tablero apenas se funda con el negro.",
    [S_INSTR_SDR] = "Elige el blanco que te resulte cómodo para documentos y páginas web: "
                    "las aplicaciones normales tendrán este brillo.",
    [S_STEP_OF] = "PASO %d DE %d",
    [S_NITS] = "nits",
    [S_DONE_LABEL] = "CALIBRACIÓN COMPLETADA",
    [S_DONE_TITLE] = "Tus ajustes HDR",
    [S_DONE_MERGE] = "añade estas claves a la regla existente del monitor",
    [S_TILE_PEAK] = "PICO",
    [S_TILE_FULL] = "PANTALLA COMPLETA",
    [S_TILE_BLACK] = "NEGRO",
    [S_TILE_SDR] = "BLANCO SDR",
    [S_WAIT_BADGE] = "ESPERANDO HDR",
    [S_WAIT_TITLE] = "El HDR está desactivado en %s",
    [S_WAIT_BODY] = "La ventana no está en una salida HDR. Activa el HDR en tu compositor "
                    "(Hyprland: cm = hdr, bitdepth = 10): la prueba continuará sola.",
    [S_THIS_DISPLAY] = "esta pantalla",
    [S_ST_NOT_ACTIVE] = "El HDR no está activo en esta pantalla: consulta la nota bajo la lista.",
    [S_ST_RESCANNED] = "Pantallas actualizadas.",
    [S_ST_COPIED] = "Copiado al portapapeles.",
    [S_ST_COPY_FAIL] = "Error al copiar: ¿está instalado wl-clipboard?",
    [S_ST_SAVED] = "Guardado en %s",
    [S_ST_SAVE_FAIL] = "No se pudo escribir el archivo de resultados.",
};

static const char *const PT[S_COUNT] = {
    [S_LANG_NAME] = "Português",
    [S_TAGLINE] = "CALIBRAÇÃO HDR",
    [S_SELECT_TITLE] = "Escolha um monitor",
    [S_SELECT_SUBTITLE] = "A compatibilidade HDR de cada monitor é verificada antes da calibração.",
    [S_NO_DISPLAY] = "Nenhum monitor encontrado.",
    [S_BADGE_ON] = "HDR ATIVO",
    [S_BADGE_OFF] = "HDR DESATIVADO",
    [S_BADGE_SDR] = "SOMENTE SDR",
    [S_BADGE_UNKNOWN] = "DESCONHECIDO",
    [S_ADV_READY_T] = "Pronto para calibrar",
    [S_ADV_READY_B] = "O HDR está ativo neste monitor. Pressione Enter para começar.",
    [S_ADV_OFF_T] = "Este monitor suporta HDR, mas ele está desativado",
    [S_ADV_OFF_B] = "No Hyprland, adicione  cm = hdr  e  bitdepth = 10  à regra deste monitor. "
                    "A lista se atualiza sozinha quando o HDR é ativado.",
    [S_ADV_SDR_T] = "Sem suporte a HDR",
    [S_ADV_SDR_B] = "O EDID do monitor não anuncia HDR10 (SMPTE ST 2084), então ele não pode ser calibrado aqui.",
    [S_ADV_UNK_T] = "Suporte a HDR desconhecido",
    [S_ADV_UNK_B] = "Não foi possível ler o EDID deste monitor e o compositor informa que o HDR está desativado.",
    [S_EDID_NONE] = "Nenhum EDID disponível para esta saída",
    [S_EDID_NO_HDR] = "Sem metadados HDR no EDID",
    [S_EDID_PEAK] = "pico de %s nits",
    [S_KEY_CHOOSE] = "Escolher monitor",
    [S_KEY_CALIBRATE] = "Calibrar",
    [S_KEY_RESCAN] = "Atualizar",
    [S_KEY_FULLSCREEN] = "Tela cheia",
    [S_KEY_QUIT] = "Sair",
    [S_KEY_LANGUAGE] = "Idioma",
    [S_KEY_ADJUST] = "Ajustar",
    [S_KEY_FINE] = "Fino",
    [S_KEY_NEXT] = "Próximo",
    [S_KEY_BACK] = "Voltar",
    [S_KEY_RESET] = "Redefinir",
    [S_KEY_HIDE] = "Ocultar",
    [S_KEY_SAVE] = "Salvar",
    [S_KEY_COPY] = "Copiar",
    [S_KEY_FORMAT] = "Trocar formato",
    [S_KEY_CHOOSE_DISPLAY] = "Escolher um monitor",
    [S_STEP_PEAK] = "Brilho máximo",
    [S_STEP_FULL] = "Brilho em tela cheia",
    [S_STEP_BLACK] = "Nível de preto",
    [S_STEP_SDR] = "Branco SDR",
    [S_INSTR_PEAK] = "Diminua o valor até o tabuleiro aparecer no quadrado claro "
                     "e depois aumente até ele acabar de desaparecer.",
    [S_INSTR_FULL] = "O mesmo teste com a tela inteira clara. Aumente o valor até o tabuleiro acabar de desaparecer.",
    [S_INSTR_BLACK] = "De preferência num ambiente escuro. Diminua o valor até o tabuleiro acabar de se fundir com o preto.",
    [S_INSTR_SDR] = "Escolha o branco que achar confortável para documentos e páginas web: "
                    "os aplicativos comuns terão esse brilho.",
    [S_STEP_OF] = "ETAPA %d DE %d",
    [S_NITS] = "nits",
    [S_DONE_LABEL] = "CALIBRAÇÃO CONCLUÍDA",
    [S_DONE_TITLE] = "Suas configurações HDR",
    [S_DONE_MERGE] = "mescle estas chaves com a regra existente do monitor",
    [S_TILE_PEAK] = "PICO",
    [S_TILE_FULL] = "TELA CHEIA",
    [S_TILE_BLACK] = "PRETO",
    [S_TILE_SDR] = "BRANCO SDR",
    [S_WAIT_BADGE] = "AGUARDANDO HDR",
    [S_WAIT_TITLE] = "O HDR está desativado em %s",
    [S_WAIT_BODY] = "A janela não está em uma saída HDR. Ative o HDR no seu compositor "
                    "(Hyprland: cm = hdr, bitdepth = 10): o teste continuará sozinho.",
    [S_THIS_DISPLAY] = "este monitor",
    [S_ST_NOT_ACTIVE] = "O HDR não está ativo neste monitor: veja a nota abaixo da lista.",
    [S_ST_RESCANNED] = "Monitores atualizados.",
    [S_ST_COPIED] = "Copiado para a área de transferência.",
    [S_ST_COPY_FAIL] = "Falha ao copiar: o wl-clipboard está instalado?",
    [S_ST_SAVED] = "Salvo em %s",
    [S_ST_SAVE_FAIL] = "Não foi possível gravar o arquivo de resultado.",
};

static const char *const RU[S_COUNT] = {
    [S_LANG_NAME] = "Русский",
    [S_TAGLINE] = "КАЛИБРОВКА HDR",
    [S_SELECT_TITLE] = "Выберите монитор",
    [S_SELECT_SUBTITLE] = "Перед калибровкой каждый монитор проверяется на поддержку HDR.",
    [S_NO_DISPLAY] = "Мониторы не найдены.",
    [S_BADGE_ON] = "HDR ВКЛ",
    [S_BADGE_OFF] = "HDR ВЫКЛ",
    [S_BADGE_SDR] = "ТОЛЬКО SDR",
    [S_BADGE_UNKNOWN] = "НЕИЗВЕСТНО",
    [S_ADV_READY_T] = "Готово к калибровке",
    [S_ADV_READY_B] = "HDR на этом мониторе включён. Нажмите Enter, чтобы начать.",
    [S_ADV_OFF_T] = "Монитор поддерживает HDR, но он выключен",
    [S_ADV_OFF_B] = "В Hyprland добавьте  cm = hdr  и  bitdepth = 10  в правило этого монитора. "
                    "Список обновится сам, когда HDR включится.",
    [S_ADV_SDR_T] = "Нет поддержки HDR",
    [S_ADV_SDR_B] = "EDID монитора не сообщает о поддержке HDR10 (SMPTE ST 2084), поэтому здесь его нельзя откалибровать.",
    [S_ADV_UNK_T] = "Поддержка HDR неизвестна",
    [S_ADV_UNK_B] = "Не удалось прочитать EDID этого монитора, а композитор сообщает, что HDR выключен.",
    [S_EDID_NONE] = "EDID для этого выхода недоступен",
    [S_EDID_NO_HDR] = "В EDID нет метаданных HDR",
    [S_EDID_PEAK] = "пик %s нит",
    [S_KEY_CHOOSE] = "Выбор монитора",
    [S_KEY_CALIBRATE] = "Калибровать",
    [S_KEY_RESCAN] = "Обновить",
    [S_KEY_FULLSCREEN] = "Полный экран",
    [S_KEY_QUIT] = "Выход",
    [S_KEY_LANGUAGE] = "Язык",
    [S_KEY_ADJUST] = "Настроить",
    [S_KEY_FINE] = "Точно",
    [S_KEY_NEXT] = "Далее",
    [S_KEY_BACK] = "Назад",
    [S_KEY_RESET] = "Сбросить",
    [S_KEY_HIDE] = "Скрыть",
    [S_KEY_SAVE] = "Сохранить",
    [S_KEY_COPY] = "Копировать",
    [S_KEY_FORMAT] = "Сменить формат",
    [S_KEY_CHOOSE_DISPLAY] = "Выбрать монитор",
    [S_STEP_PEAK] = "Пиковая яркость",
    [S_STEP_FULL] = "Яркость на весь экран",
    [S_STEP_BLACK] = "Уровень чёрного",
    [S_STEP_SDR] = "Белый SDR",
    [S_INSTR_PEAK] = "Уменьшайте значение, пока в ярком квадрате не появится шахматный узор, "
                     "затем увеличивайте его до момента, когда узор исчезнет.",
    [S_INSTR_FULL] = "Тот же тест, но ярким становится весь экран. Увеличивайте значение до момента, когда узор исчезнет.",
    [S_INSTR_BLACK] = "Лучше в тёмной комнате. Уменьшайте значение до момента, когда узор сольётся с чёрным.",
    [S_INSTR_SDR] = "Выберите белый, комфортный для документов и веб-страниц: "
                    "обычные приложения будут такой яркости.",
    [S_STEP_OF] = "ШАГ %d ИЗ %d",
    [S_NITS] = "нит",
    [S_DONE_LABEL] = "КАЛИБРОВКА ЗАВЕРШЕНА",
    [S_DONE_TITLE] = "Ваши настройки HDR",
    [S_DONE_MERGE] = "добавьте эти ключи в существующее правило монитора",
    [S_TILE_PEAK] = "ПИК",
    [S_TILE_FULL] = "ВЕСЬ ЭКРАН",
    [S_TILE_BLACK] = "ЧЁРНЫЙ",
    [S_TILE_SDR] = "БЕЛЫЙ SDR",
    [S_WAIT_BADGE] = "ОЖИДАНИЕ HDR",
    [S_WAIT_TITLE] = "HDR выключен: %s",
    [S_WAIT_BODY] = "Окно находится не на HDR-выходе. Включите HDR в композиторе "
                    "(Hyprland: cm = hdr, bitdepth = 10): тест продолжится автоматически.",
    [S_THIS_DISPLAY] = "этот монитор",
    [S_ST_NOT_ACTIVE] = "HDR на этом мониторе не активен: см. примечание под списком.",
    [S_ST_RESCANNED] = "Список мониторов обновлён.",
    [S_ST_COPIED] = "Скопировано в буфер обмена.",
    [S_ST_COPY_FAIL] = "Не удалось скопировать: установлен ли wl-clipboard?",
    [S_ST_SAVED] = "Сохранено в %s",
    [S_ST_SAVE_FAIL] = "Не удалось записать файл с результатом.",
};

static const char *const ZH[S_COUNT] = {
    [S_LANG_NAME] = "中文",
    [S_TAGLINE] = "HDR 校准",
    [S_SELECT_TITLE] = "选择显示器",
    [S_SELECT_SUBTITLE] = "校准前会检查每台显示器的 HDR 支持情况。",
    [S_NO_DISPLAY] = "未找到显示器。",
    [S_BADGE_ON] = "HDR 已开启",
    [S_BADGE_OFF] = "HDR 已关闭",
    [S_BADGE_SDR] = "仅 SDR",
    [S_BADGE_UNKNOWN] = "未知",
    [S_ADV_READY_T] = "可以开始校准",
    [S_ADV_READY_B] = "此显示器已开启 HDR。按 Enter 开始。",
    [S_ADV_OFF_T] = "此显示器支持 HDR，但未开启",
    [S_ADV_OFF_B] = "在 Hyprland 中，为此显示器的规则添加  cm = hdr  和  bitdepth = 10。"
                    "开启 HDR 后列表会自动刷新。",
    [S_ADV_SDR_T] = "不支持 HDR",
    [S_ADV_SDR_B] = "此显示器的 EDID 未声明支持 HDR10（SMPTE ST 2084），因此无法在此校准。",
    [S_ADV_UNK_T] = "HDR 支持情况未知",
    [S_ADV_UNK_B] = "无法读取此显示器的 EDID，且合成器报告 HDR 已关闭。",
    [S_EDID_NONE] = "此输出没有可用的 EDID",
    [S_EDID_NO_HDR] = "EDID 中没有 HDR 元数据",
    [S_EDID_PEAK] = "峰值 %s 尼特",
    [S_KEY_CHOOSE] = "选择显示器",
    [S_KEY_CALIBRATE] = "校准",
    [S_KEY_RESCAN] = "重新扫描",
    [S_KEY_FULLSCREEN] = "全屏",
    [S_KEY_QUIT] = "退出",
    [S_KEY_LANGUAGE] = "语言",
    [S_KEY_ADJUST] = "调节",
    [S_KEY_FINE] = "微调",
    [S_KEY_NEXT] = "下一步",
    [S_KEY_BACK] = "返回",
    [S_KEY_RESET] = "重置",
    [S_KEY_HIDE] = "隐藏",
    [S_KEY_SAVE] = "保存文件",
    [S_KEY_COPY] = "复制",
    [S_KEY_FORMAT] = "切换格式",
    [S_KEY_CHOOSE_DISPLAY] = "选择显示器",
    [S_STEP_PEAK] = "峰值亮度",
    [S_STEP_FULL] = "全屏亮度",
    [S_STEP_BLACK] = "黑位",
    [S_STEP_SDR] = "SDR 白色",
    [S_INSTR_PEAK] = "先调低数值，直到亮色方块中出现棋盘格；再调高数值，直到棋盘格刚好消失。",
    [S_INSTR_FULL] = "同样的测试，但整个屏幕都是亮的。调高数值，直到棋盘格刚好消失。",
    [S_INSTR_BLACK] = "最好在暗室中进行。调低数值，直到棋盘格刚好融入黑色。",
    [S_INSTR_SDR] = "选择你觉得看文档和网页时舒适的白色：普通应用将以此亮度显示。",
    [S_STEP_OF] = "第 %d 步，共 %d 步",
    [S_NITS] = "尼特",
    [S_DONE_LABEL] = "校准完成",
    [S_DONE_TITLE] = "你的 HDR 设置",
    [S_DONE_MERGE] = "将这些键合并到该显示器现有的规则中",
    [S_TILE_PEAK] = "峰值",
    [S_TILE_FULL] = "全屏",
    [S_TILE_BLACK] = "黑色",
    [S_TILE_SDR] = "SDR 白色",
    [S_WAIT_BADGE] = "等待 HDR",
    [S_WAIT_TITLE] = "%s 的 HDR 已关闭",
    [S_WAIT_BODY] = "窗口不在 HDR 输出上。请在合成器中开启 HDR（Hyprland：cm = hdr，bitdepth = 10），测试会自动继续。",
    [S_THIS_DISPLAY] = "此显示器",
    [S_ST_NOT_ACTIVE] = "此显示器未开启 HDR：请查看列表下方的说明。",
    [S_ST_RESCANNED] = "已重新扫描显示器。",
    [S_ST_COPIED] = "已复制到剪贴板。",
    [S_ST_COPY_FAIL] = "复制失败：是否已安装 wl-clipboard？",
    [S_ST_SAVED] = "已保存到 %s",
    [S_ST_SAVE_FAIL] = "无法写入结果文件。",
};

static const char *const *const TABLES[LANG_COUNT] = {
    [LANG_EN] = EN, [LANG_FR] = FR, [LANG_ES] = ES, [LANG_PT] = PT, [LANG_RU] = RU, [LANG_ZH] = ZH,
};

static Lang current = LANG_EN;

void i18n_set(Lang lang)
{
    current = (lang >= 0 && lang < LANG_COUNT) ? lang : LANG_EN;
}

Lang i18n_get(void)
{
    return current;
}

const char *i18n_raw(Lang lang, Str s)
{
    if (lang < 0 || lang >= LANG_COUNT || s < 0 || s >= S_COUNT)
        return NULL;
    return TABLES[lang][s];
}

const char *tr(Str s)
{
    const char *text = i18n_raw(current, s);

    if (!text)
        text = i18n_raw(LANG_EN, s);
    return text ? text : "";
}

Lang i18n_from_code(const char *code)
{
    static const struct { const char *prefix; Lang lang; } CODES[] = {
        { "fr", LANG_FR }, { "es", LANG_ES }, { "pt", LANG_PT }, { "ru", LANG_RU }, { "zh", LANG_ZH }, { "en", LANG_EN },
    };

    if (!code)
        return LANG_EN;
    for (size_t i = 0; i < sizeof CODES / sizeof CODES[0]; i++) {
        const size_t n = strlen(CODES[i].prefix);
        /* "fr", "fr_FR", "fr-CA", "fr.UTF-8"; not "fry" */
        if (strncmp(code, CODES[i].prefix, n) == 0 && (code[n] == '\0' || code[n] == '_' || code[n] == '-' || code[n] == '.'))
            return CODES[i].lang;
    }
    return LANG_EN;
}

Lang i18n_detect(void)
{
    static const char *const VARS[] = { "LC_ALL", "LC_MESSAGES", "LANG" };

    for (size_t i = 0; i < sizeof VARS / sizeof VARS[0]; i++) {
        const char *v = getenv(VARS[i]);
        if (v && v[0])
            return i18n_from_code(v);
    }
    return LANG_EN;
}
