// typing game

#include "kernel/types.h"
#include "kernel/stat.h"
#include "user/user.h"
#include "kernel/fcntl.h"

// -- ⇩ GPT-6 ⑨ ⇩ --

struct question_line {
  const char *display;  // 画面に表示する日本語
  const char *answer;   // 入力するローマ字
};

struct question_set {
    const char *title;
    struct question_line *lines;
    int count;
};

struct question_line iroha[] = {
    {"色は匂へど 散りぬるを", "irohanihohedotirinuruwo"},
    {"我が世誰ぞ 常ならむ", "wagayotarezotunenaramu"},
    {"有為の奥山 今日越えて", "uinookuyamakyoukoete"},
    {"浅き夢見じ 酔ひもせず", "asakiyumemijiyohimosezu"}
};

struct question_line jugemu[] = {
    {"寿限無 寿限無", "jugemujugemu"},
    {"五劫の擦り切れ", "gokounosurikire"},
    {"海砂利水魚の", "kaijarisuigyono"},
    {"水行末 雲来末 風来末", "suigyoumatuunraimatufuuraimatu"},
    {"食う寝るところに 住むところ", "kuunerutokoronisumutokoro"},
    {"やぶら小路の 藪柑子", "yaburakouzinoburakouzi"},
    {"パイポ パイポ", "paipopaipo"},
    {"パイポのシューリンガン", "paiponosyu-ringan"},
    {"シューリンガンのグーリンダイ", "syu-ringannnogu-rindai"},
    {"グーリンダイの", "gu-rindaino"},
    {"ポンポコピーのポンポコナーの", "ponpokopi-noponpokona-no"},
    {"長久命の長助", "tyoukyuumeinotyousuke"}
};

struct question_line makura[] = {
    {"春はあけぼの", "haruhaakebono"},
    {"やうやう白くなりゆく山ぎは", "yauyausirokunariyukuyamagiha"},
    {"少し明かりて", "sukosiakarite"},
    {"紫だちたる雲の", "murasakidatitarukumono"},
    {"細くたなびきたる", "hosokutanabikitaru"},

    {"夏は夜", "natuhayoru"},
    {"月の頃はさらなり", "tukinokorohasaranari"},
    {"闇もなほ", "yamimonaho"},
    {"蛍の多く飛びちがひたる", "hotarunoookutobitigahitaru"},
    {"また ただ一つ二つなど", "matatadahitotufutatunado"},
    {"ほのかにうち光りて行くも", "honokaniutihikariteyukumo"},
    {"をかし", "wokasi"},

    {"秋は夕暮れ", "akihayuugure"},
    {"夕日のさして", "yuuhinosasite"},
    {"山の端いと近うなりたるに", "yamanohaitotikounaritaruni"},
    {"烏の寝どころへ行くとて", "karasunonedokoroheikutote"},
    {"三つ四つ 二つ三つなど", "mittuyottufutatumittunado"},
    {"飛び急ぐさへあはれなり", "tobiisogusaheaharenari"},

    {"冬はつとめて", "fuyuhatutomete"},
    {"雪の降りたるは言ふべきにもあらず", "yukinofuritaruhaifubekinimoarazu"},
    {"霜のいと白きも", "simonoitosirokimo"},
    {"またさらでも", "matasarademo"},
    {"いと寒きに", "itosamukini"},
    {"火など急ぎおこして", "hinadoisogiokosite"},
    {"炭もて渡るも", "sumimotewatarumo"},
    {"いとつきづきし", "itotukidukisi"},
    {"昼になりて", "hiruninarite"},
    {"ゆるくゆるびもていけば", "yurukuyurubimoteikeba"},
    {"火桶の火も", "hiokenohimo"},
    {"白き灰がちになりて わろし", "sirokihaigatininaritewarosi"}
};

struct question_set sets[] = {
    {"いろは唄", iroha, sizeof(iroha) / sizeof(iroha[0])},
    {"寿限無", jugemu, sizeof(jugemu) / sizeof(jugemu[0])},
    {"枕草子", makura, sizeof(makura) / sizeof(makura[0])}
};

// -- ⇧ GPT-6 ⑨ ⇧ --

int prepare(void);
void wait_start(int fd);
int typing_line(int fd, const struct question_line *line, int *miss_count);
int check_char(char input, char expected);
void show_result(int miss_count, int time);

int main(void) {
    int fd;
    int miss_count = 0;
    int num_task;
    num_task = prepare();
    struct question_set *selected = &sets[num_task - 1]; // GPT-6 ⑨

    fd = open("rawconsole", O_RDONLY);
    if (fd < 0) {
        printf("rawconsole: open failed\n");
        exit(1);
    }

    printf("表示された通りのローマ字入力以外はmiss判定となる仕様です\n");
    printf("準備ができたらspaceキーを押してください\n");

    wait_start(fd);
    printf("測定開始\n");
    int start = uptime();

    for (int i = 0; i < selected->count; i++) {
        typing_line(fd, &selected->lines[i], &miss_count);
    }

    int end = uptime();

    show_result(miss_count, end - start);

    exit(0);
}

int prepare() {
    int fd;
    char c;
    int n;

    printf("課題文を選んでください\n"
            "① いろは唄 (長さ：短)\n"
            "② 寿限無 (長さ：中)\n"
            "③ 枕草子 (長さ：長)\n"
            "1,2,3のいずれかを入力しenterキーを押して決定\n"
            "決定前ならbackspaceキーで選択取り消し可能");
    
    fd = open("console", O_RDONLY);
    if (fd < 0) {
        printf("console: open failed\n");
        exit(1);
    }

    while(1) {
        read(fd, &c, 1);
        if (c >= '1' && c <= '3') {
            n = c - '0';
            if (n == 1) {
                printf("① いろは唄 が選択されました\n");
            } else if (n == 2) {
                printf("② 寿限無 が選択されました\n");
            } else {
                printf("③ 枕草子 が選択されました\n");
            }
            break;
        } else {
            printf("1,2,3のいずれかを入力してください\n");
        }
    }
    close(fd);

    return n;
}

void wait_start(int fd) {
    char c;

    if (fd < 0) {
        printf("rawconsole: open failed\n");
        exit(1);
    }

    while (1) {
        read(fd, &c, 1);

        if (c == ' ') {
            break;
        }
    }
}

int typing_line(
    int fd,
    const struct question_line *line,
    int *miss_count
) {
    int j = 0;
    char input;

    printf("%s\n", line->display);
    printf("%s\n", line->answer);

    while (line->answer[j] != '\0') {
        if (read(fd, &input, 1) != 1) {
            return -1;
        }

        if (check_char(input, line->answer[j])) {
            j++;
        } else {
            printf("miss\n");
            (*miss_count)++;
        }
    }

    printf("OK!\n");
    return 0;
}

int check_char(char input, char expected)
{
    if (input == expected) {
        return 1;
    } else {
        return 0;
    }
}

void show_result(int miss_count, int time) {
    printf("結果\n");
    printf("ミスタイプ %d 回\n", miss_count);
    if (miss_count == 0) {
        printf("パーフェクト！\n");
    }
    printf("タイム(tick数) %d", time);
}