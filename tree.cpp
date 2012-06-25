/*
** L-System による木の生成
*/
#include <cmath>
#if defined(WIN32)
//#  pragma comment(linker, "/subsystem:\"windows\" /entry:\"mainCRTStartup\"")
#  undef GL_GLEXT_PROTOTYPES
#  include "glut.h"
#elif defined(__APPLE__) || defined(MACOSX)
#  include <GLUT/glut.h>
#else
#  include <GL/glut.h>
#endif
#include "tree.h"
#include "extrusion.h"
#include "Matrix.h"

/*
** 円周率 M_PI は Visual Studio の cmath では定義されていない
*/
#ifndef M_PI
#  define M_PI 3.14159265358979323846
#endif

/*
** 軸回転 (+/-) の角度のステップ
*/
static const double rotate = 120.0 * M_PI / 180.0;

/*
** 折り曲げ (>/<) 角度のステップ
*/
static const double bend = 30.0 * M_PI / 180.0;

/*
** 基準の枝の根元の位置
*/
static const double base[] = { 0.0, 0.0, 0.0, 1.0 };

/*
** 基準の枝の先端の位置（木が伸びる方向）
*/
static const double top[] = { 0.0, 0.2, 0.0, 1.0 };
  
/*
** 軸の節点位置
*/
#define MAXSPINE 100000               // 節点の最大数
static double spine[MAXSPINE][3];     // 節点の位置
static int nspine;                    // 現在の節点数

/*
** 分岐の開始接点番号
*/
#define MAXBRANCH 100000              // 分岐の最大数
static int branch[MAXBRANCH];         // 分岐点の節点番号
static int nbranch;                   // 現在の分岐点数

/*
** 木の断面形状
*/
#define NCS 8                         // 断面の頂点数
static double cs[NCS][2];             // 断面の頂点位置
static const double radius = 0.02;    // 断面の半径

/*
** 木の色
*/
static const GLfloat wood[] = { 0.5f, 0.3f, 0.1f, 1.0f };

/*
** タートルの処理
*/
static void turtle(const char *p)
{
  for (; *p != '\0'; ++p) {
    static Matrix m;
 
    switch (*p){

    case 'F': // 前進
      m.translate(top);
      if (nspine >= MAXSPINE - 1) throw "Too long spine";
      m.projection(base, spine[nspine++]);
      break;
      
    case '+': // 軸右回転
      m.rotate( rotate, top);
      break;
    case '-': // 軸左回転
      m.rotate(-rotate, top);
      break;
      
    case '>': // 右分岐
      m.rotate( bend, 0.0, 0.0, 1.0);
      break;
    case '<': // 左分岐
      m.rotate(-bend, 0.0, 0.0, 1.0);
      break;
      
    case '[': // 現在位置保存
      m.push();
      break;
    case ']': // 保存位置復帰
      m.pop();
      if (nspine >= MAXSPINE - 1) throw "Too long spine";
      if (nbranch >= MAXBRANCH - 1) throw "Too many branches";
      m.projection(base, spine[branch[nbranch++] = nspine++]);
      break;
      
    default:
      break;
    }
  }
}

/*
** 生成文法の処理
*/
static void production(const char *istr, const char * const *rstr, int iter)
{
  if (--iter >= 0) {
    for (const char *p = istr; *p; ++p) {    // 初期文字列から１文字取り出す
      const char * const *q;

      for (q = rstr; *q; ++q) {              // 規則をひとつ取り出す
        if (*p == **q) {                    // 初期文字列の文字と規則の１文字目を比較
          production(*q + 2, rstr, iter);    // 一致したら初期文字列をその規則で書き換える
          break;
        }
      }
      
      if (*q == 0) {                        // 一致する規則が見つからなかったら
        const char r[2] = { *p, 0 };        // 初期文字列の文字の処理を実行する
        turtle(r);
      }
    }
  }
  else turtle(istr);
}

/*
** 木の生成
*/
void generateTree(const char *initial, const char * const *rule, int level)
{
  // 断面形状を生成する
  for (int i = 0; i < NCS; ++i) {
    double t = 2.0 * M_PI * (double)i / (double)NCS;
    
    cs[i][0] = radius * cos(t);
    cs[i][1] = radius * sin(t);
  }
  
  // 最初の節点に木の根元の位置を設定する
  nspine = nbranch = 0;
  spine[nspine][0] = base[0] / base[3];
  spine[nspine][1] = base[1] / base[3];
  spine[nspine][2] = base[2] / base[3];
  nspine++;

  // 木を生成する
  production(initial, rule, level);

  // 最後の分岐に最後の節点番号を登録する
  branch[nbranch++] = nspine++;
}

/*
** 木の描画
*/
void drawTree(void)
{
  // 材質の設定
  glMaterialfv(GL_FRONT, GL_DIFFUSE, wood);

  // 描画
  for (int i = 0, j = 0; i < nbranch; ++i) {
#if 1
    extrusion(cs, sizeof cs / sizeof cs[0], spine + j, branch[i] - j);
    j = branch[i];
#else
    glBegin(GL_LINE_STRIP);
    while (j < branch[i]) glVertex4dv(spine[j++]);
    glEnd();
#endif
  }
}
