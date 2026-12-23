/*
===========================================================================

Doom 3 GPL Source Code
Copyright (C) 1999-2011 id Software LLC, a ZeniMax Media company. 

This file is part of the Doom 3 GPL Source Code (?Doom 3 Source Code?).  

Doom 3 Source Code is free software: you can redistribute it and/or modify
it under the terms of the GNU General Public License as published by
the Free Software Foundation, either version 3 of the License, or
(at your option) any later version.

Doom 3 Source Code is distributed in the hope that it will be useful,
but WITHOUT ANY WARRANTY; without even the implied warranty of
MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
GNU General Public License for more details.

You should have received a copy of the GNU General Public License
along with Doom 3 Source Code.  If not, see <http://www.gnu.org/licenses/>.

In addition, the Doom 3 Source Code is also subject to certain additional terms. You should have received a copy of these additional terms immediately following the terms and conditions of the GNU General Public License which accompanied the Doom 3 Source Code.  If not, please request a copy in writing from id Software at the address below.

If you have questions concerning this license or the applicable additional terms, you may contact in writing id Software LLC, c/o ZeniMax Media Inc., Suite 120, Rockville, Maryland 20850 USA.

===========================================================================
*/
/*
===============================================================================

	[EN] File overview: defines idRectangle, the basic 2D rectangle used by the
	     Doom 3 GUI (x, y = top-left corner, w, h = width/height, in GUI screen
	     units), its inline operators and helpers, plus idRegion (a simple list of
	     rectangles used for hit-test regions). Rectangle operations are also used
	     to pass GUI rects/colours as idVec4 (x,y,w,h <-> x,y,z,w). String() is
	     implemented separately in DeviceContext.cpp. Note (original quirk):
	     Rotate() calls extern RotateVector(), whose only definition in the tree is
	     in neo/tools/radiant/EditorBrush.cpp, so calling Rotate() from ui code
	     would fail to link (it is currently unused).

	[RU] Обзор файла: определяет idRectangle — базовый 2D-прямоугольник, используемый
	     GUI Doom 3 (x, y — левый верхний угол, w, h — ширина и высота в единицах
	     экрана GUI), его встроенные операторы и помощники, а также idRegion
	     (простой список прямоугольников для областей попадания). Операции с
	     прямоугольниками также передают их как idVec4 (x,y,w,h <-> x,y,z,w).
	     String() реализован отдельно в DeviceContext.cpp. Замечание (особенность
	     оригинала): Rotate() вызывает extern RotateVector(), единственное определение
	     которого в дереве — в neo/tools/radiant/EditorBrush.cpp, поэтому вызов Rotate()
	     из кода ui не слинковался бы (сейчас он не используется).

===============================================================================
*/
#ifndef IDRECTANGLE_H_
#define IDRECTANGLE_H_
// [EN] Existing comment translation: "simple rectangle".
// [RU] Перевод существующего комментария: «простой прямоугольник».
//
// simple rectangle
//
/*
====================
[EN] RotateVector (free function, declared extern here): rotates point v around
     origin by angle a (degrees? passed separately as precomputed cosine c and sine s).
     Defined only in neo/tools/radiant/EditorBrush.cpp in this source tree
     (original quirk; declared here for idRectangle::Rotate, which is unused).
     @param v [EN] point to rotate in place.
              [RU] точка, которую нужно повернуть на месте.
     @param origin [EN] rotation centre.
                   [RU] центр поворота.
     @param a [EN] rotation angle passed for reference.
              [RU] угол поворота (передаётся для справки).
     @param c [EN] precomputed cosine of the angle.
              [RU] заранее вычисленный косинус угла.
     @param s [EN] precomputed sine of the angle.
              [RU] заранее вычисленный синус угла.
[RU] RotateVector (свободная функция, объявлена extern): поворачивает точку v вокруг
     origin на угол a (в радианах/градусах — отдельно передаются косинус c и синус s).
     В этом дереве исходников определена только в neo/tools/radiant/EditorBrush.cpp
     (особенность оригинала; объявлена для idRectangle::Rotate, который не используется).
====================
*/
extern void RotateVector(idVec3 &v, idVec3 origin, float a, float c, float s);
/*
====================
[EN] idRectangle: axis-aligned rectangle in 2D GUI coordinates (fields stored as
     four consecutive floats x, y, w, h). Used everywhere in the UI code for window
     layout, text areas, clipping, drawing and for GUI state variables of type
     idWinRectangle; also convertible to/from idVec4.
[RU] idRectangle: прямоугольник в 2D-координатах GUI (четыре последовательных поля
     float: x, y, w, h). Используется повсюду в UI-коде для разметки окон, текстовых
     областей, обрезки, рисования и для переменных состояния GUI типа idWinRectangle;
     также преобразуется в idVec4 и обратно.
====================
*/
class idRectangle {
public:
// [EN] x: horizontal position of the left edge in GUI units (existing suffix comment: "horiz position").
// [RU] x: горизонтальная позиция левого края в единицах GUI (существующий комментарий: «horiz position»).
	float x;    // horiz position
// [EN] y: vertical position of the top edge in GUI units (existing suffix comment: "vert position").
// [RU] y: вертикальная позиция верхнего края в единицах GUI (существующий комментарий: «vert position»).
	float y;    // vert position
// [EN] w: rectangle width in GUI units (existing suffix comment: "width").
// [RU] w: ширина прямоугольника в единицах GUI (существующий комментарий: «width»).
	float w;    // width
// [EN] h: rectangle height in GUI units (existing suffix comment: "height;").
// [RU] h: высота прямоугольника в единицах GUI (существующий комментарий: «height;»).
	float h;    // height;
// [EN] Default constructor: creates an empty rectangle at (0,0) with zero size.
// [RU] Конструктор по умолчанию: пустой прямоугольник в (0,0) с нулевым размером.
	idRectangle() { x = y = w= h = 0.0; }
/*
====================
[EN] Constructor from coordinates and size.
     @param ix [EN] left edge x.
               [RU] x левого края.
     @param iy [EN] top edge y.
               [RU] y верхнего края.
     @param iw [EN] width.
               [RU] ширина.
     @param ih [EN] height.
               [RU] высота.
[RU] Конструктор по координатам и размеру.
====================
*/
	idRectangle(float ix, float iy, float iw, float ih) { x = ix; y = iy; w = iw; h = ih; }
// [EN] Bottom: returns the y coordinate of the bottom edge (y + height).
// [RU] Bottom: возвращает y-координату нижнего края (y + высота).
	float Bottom() const { return y + h; }
// [EN] Right: returns the x coordinate of the right edge (x + width).
// [RU] Right: возвращает x-координату правого края (x + ширина).
	float Right() const { return x + w; }
/*
====================
[EN] Offset: moves the rectangle by adding (x, y) to its position; size is unchanged.
     @param x [EN] horizontal offset to add.
              [RU] добавляемое горизонтальное смещение.
     @param y [EN] vertical offset to add.
              [RU] добавляемое вертикальное смещение.
[RU] Offset: сдвигает прямоугольник, прибавляя (x, y) к позиции; размер не меняется.
====================
*/
	void Offset (float x, float y) { 
		this->x += x;
		this->y += y;
	}
/*
====================
[EN] Contains: hit test. Returns false for a degenerate zero-size rectangle
     (w == 0 && h == 0); otherwise true if the point lies inside or on the border
     (inclusive comparisons x..Right(), y..Bottom()). Note: a rectangle with only
     one of w/h equal to 0 still uses the normal check (original behavior).
     @param xt [EN] test point x coordinate.
                [RU] x-координата проверяемой точки.
     @param yt [EN] test point y coordinate.
                [RU] y-координата проверяемой точки.
     @return [EN] true if the point is inside/on the rectangle, false otherwise.
             [RU] true, если точка внутри/на границе прямоугольника, иначе false.
[RU] Contains: проверка попадания. Для вырожденного прямоугольника нулевого размера
     (w == 0 && h == 0) возвращает false; иначе true, если точка внутри или на границе
     (включительные сравнения x..Right(), y..Bottom()). Замечание: если нулю равен
     только один из w/h, используется обычная проверка (так в оригинале).
====================
*/
	bool Contains(float xt, float yt) {
		if (w == 0.0 && h == 0.0) {
			return false;
		}
		if (xt >= x && xt <= Right() && yt >= y && yt <= Bottom()) {
			return true;
		}
		return false;
	}
// [EN] Empty: resets the rectangle to (0,0) with zero width and height.
// [RU] Empty: сбрасывает прямоугольник в (0,0) с нулевой шириной и высотой.
	void Empty() { x = y = w = h = 0.0; };

/*
====================
[EN] ClipAgainst: clips this rectangle against container r. If sizeOnly is false,
     the position is first pushed inside r (x >= r.x, y >= r.y); then width/height
     are reduced so the right/bottom edges do not exceed r's right/bottom.
     Original quirks: the container is passed by value; the rectangle is never
     grown back when already inside; if this rectangle starts completely outside r
     (x beyond r's right or y beyond r's bottom), w/h can become negative.
     @param r [EN] clipping container rectangle.
                [RU] прямоугольник-контейнер для обрезки.
     @param sizeOnly [EN] true = only shrink w/h, leave x/y untouched; false = also move x/y inside r.
                     [RU] true — только уменьшить w/h, не трогая x/y; false — также сдвинуть x/y внутрь r.
[RU] ClipAgainst: обрезает этот прямоугольник по контейнеру r. Если sizeOnly == false,
     сначала позиция задвигается внутрь r (x >= r.x, y >= r.y); затем уменьшаются
     ширина/высота, чтобы правый/нижний края не выходили за правый/нижний края r.
     Особенности оригинала: контейнер передаётся по значению; прямоугольник никогда не
     расширяется обратно, если уже внутри; если он целиком вне r (x правее правого края
     r или y ниже нижнего), w/h могут стать отрицательными.
====================
*/
	void ClipAgainst(idRectangle r, bool sizeOnly) {
		if (!sizeOnly) {
			if (x < r.x) {
				x = r.x;
			}
			if (y < r.y) {
				y = r.y;
			}
		}
		if (x + w > r.x + r.w) {
			w = (r.x + r.w) - x;
		}
		if (y + h > r.y + r.h) {
			h = (r.y + r.h) - y;
		}
	}



/*
====================
[EN] Rotate: computes a rotated version of this rectangle into out. Takes centre,
     three corners p1 (top-left), p2 (top-right), p4 (bottom-left), rotates them
     with RotateVector() around the centre by angle a in degrees and writes
     out.x/out.y from p1 and out.w/out.h as the distances |p2-p1| and |p4-p1|.
     Original quirks: local p3 and p5 are unused; if a == 0 the code sets s = c = 0
     instead of sine 0 / cosine 1; only three corners are used (not an axis-aligned
     bounding box); calls RotateVector which is not defined in the ui module.
     @param a [EN] rotation angle in degrees (converted with DEG2RAD).
                 [RU] угол поворота в градусах (переводится через DEG2RAD).
     @param out [EN] output rectangle receiving the rotated corner and side lengths.
                   [RU] выходной прямоугольник: повёрнутый угол и длины сторон.
[RU] Rotate: вычисляет повёрнутый вариант прямоугольника в out. Берёт центр и три угла
     p1 (левый верх), p2 (правый верх), p4 (левый низ), поворачивает их через
     RotateVector() вокруг центра на угол a в градусах и записывает out.x/out.y из p1,
     а out.w/out.h — как расстояния |p2-p1| и |p4-p1|.
     Особенности оригинала: локальные p3 и p5 не используются; при a == 0 код ставит
     s = c = 0 вместо синуса 0 / косинуса 1; используются только три угла (это не
     осевой ограничивающий бокс); вызывается RotateVector, не определённый в модуле ui.
====================
*/
	void Rotate(float a, idRectangle &out) {
// [EN] p1..p5: corner points (x,y,0) used by Rotate(); p1=top-left, p2=top-right, p4=bottom-left;
//      p3 and p5 are declared but never filled or used (original dead locals).
// [RU] p1..p5: угловые точки (x,y,0) для Rotate(); p1=левый верх, p2=правый верх, p4=левый низ;
//      p3 и p5 объявлены, но не заполняются и не используются (мёртвые локальные переменные оригинала).
		idVec3 p1, p2, p3, p4, p5;
// [EN] c, s: cosine and sine of angle a (radians) passed to RotateVector; set to 0,0 when a==0 (quirk).
// [RU] c, s: косинус и синус угла a (радианы), передаются в RotateVector; при a==0 ставятся 0,0 (особенность).
		float c, s;
// [EN] center: rectangle centre point ((x+w)/2, (y+h)/2, 0) around which corners are rotated.
// [RU] center: центр прямоугольника ((x+w)/2, (y+h)/2, 0), вокруг которого поворачиваются углы.
		idVec3 center;
		center.Set((x + w) / 2.0, (y + h) / 2.0, 0);
		p1.Set(x, y, 0);
		p2.Set(Right(), y, 0);
		p4.Set(x, Bottom(), 0);
		if (a) {
			s = sin( DEG2RAD( a ) );
			c = cos( DEG2RAD( a ) );
		}
		else {
			s = c = 0;
		}
		RotateVector(p1, center, a, c, s);
		RotateVector(p2, center, a, c, s);
		RotateVector(p4, center, a, c, s);
		out.x = p1.x;
		out.y = p1.y;
		out.w = (p2 - p1).Length();
		out.h = (p4 - p1).Length();
	}

/*
====================
[EN] operator+=: adds another rectangle component-wise (x+=a.x, y+=a.y, w+=a.w, h+=a.h).
     @param a [EN] rectangle whose fields are added.
                [RU] прямоугольник, поля которого прибавляются.
     @return [EN] reference to this rectangle.
             [RU] ссылка на этот прямоугольник.
[RU] operator+=: покомпонентно прибавляет другой прямоугольник (x+=a.x, y+=a.y, w+=a.w, h+=a.h).
====================
*/
	idRectangle & operator+=( const idRectangle &a );
/*
====================
[EN] operator-=: subtracts another rectangle component-wise.
     @param a [EN] rectangle whose fields are subtracted.
                [RU] прямоугольник, поля которого вычитаются.
     @return [EN] reference to this rectangle.
             [RU] ссылка на этот прямоугольник.
[RU] operator-=: покомпонентно вычитает другой прямоугольник.
====================
*/
	idRectangle & operator-=( const idRectangle &a );
/*
====================
[EN] operator/= (rectangle): divides each field by the same field of a (no zero check).
     @param a [EN] divisor rectangle.
                [RU] прямоугольник-делитель.
     @return [EN] reference to this rectangle.
             [RU] ссылка на этот прямоугольник.
[RU] operator/= (прямоугольник): делит каждое поле на одноимённое поле a (без проверки нуля).
====================
*/
	idRectangle & operator/=( const idRectangle &a );
/*
====================
[EN] operator/= (scalar): divides all four fields by scalar a (via reciprocal 1/a).
     @param a [EN] scalar divisor (must be non-zero).
                [RU] скалярный делитель (должен быть не нулём).
     @return [EN] reference to this rectangle.
             [RU] ссылка на этот прямоугольник.
[RU] operator/= (скаляр): делит все четыре поля на скаляр a (через обратное 1/a).
====================
*/
	idRectangle & operator/=( const float a );
/*
====================
[EN] operator*= (scalar): multiplies all four fields by scalar a (e.g. scaling layout).
     @param a [EN] scale factor.
                [RU] масштабный коэффициент.
     @return [EN] reference to this rectangle.
             [RU] ссылка на этот прямоугольник.
[RU] operator*= (скаляр): умножает все четыре поля на скаляр a (например, масштабирование разметки).
====================
*/
	idRectangle & operator*=( const float a );
/*
====================
[EN] operator= (idVec4): assigns x=v.x, y=v.y, w=v.z, h=v.w.
     @param v [EN] vector whose components map to rectangle x, y, w, h.
                [RU] вектор, компоненты которого отображаются в x, y, w, h прямоугольника.
     @return [EN] reference to this rectangle.
             [RU] ссылка на этот прямоугольник.
[RU] operator= (idVec4): присваивает x=v.x, y=v.y, w=v.z, h=v.w.
====================
*/
	idRectangle & operator=( const idVec4 v );
/*
====================
[EN] operator==: compares rectangles. Original quirk (kept as is): the definition
     returns (x==a.x && y==a.y && w==a.w && a.h) - the last term tests a.h as a
     boolean instead of comparing h==a.h, so any rectangle with non-zero a.h compares
     equal regardless of this->h, and zero a.h compares unequal unless all other
     fields match.
     @param a [EN] rectangle to compare with.
                [RU] прямоугольник для сравнения.
     @return [EN] 1 if equal per the original expression, 0 otherwise.
             [RU] 1, если равны по исходному выражению, иначе 0.
[RU] operator==: сравнивает прямоугольники. Особенность оригинала (сохранена):
     определение возвращает (x==a.x && y==a.y && w==a.w && a.h) — последний член
     проверяет a.h как логическое значение вместо сравнения h==a.h, поэтому любой
     прямоугольник с ненулевым a.h считается равным независимо от this->h, а при
     нулевом a.h сравнение даёт неравенство, если только остальные поля не совпали.
====================
*/
	int operator==(const idRectangle &a) const;
/*
====================
[EN] operator[]: returns a reference to field number index (0=x, 1=y, 2=w, 3=h)
     by indexing (&x)[index]. No bounds checking; relies on x,y,w,h being contiguous floats.
     @param index [EN] field index 0..3.
                  [RU] индекс поля 0..3.
     @return [EN] reference to the selected float field.
             [RU] ссылка на выбранное поле float.
[RU] operator[]: возвращает ссылку на поле с номером index (0=x, 1=y, 2=w, 3=h)
     через индексацию (&x)[index]. Без проверки границ; опирается на непрерывное
     расположение x,y,w,h.
====================
*/
	float &	operator[]( const int index );
/*
====================
[EN] String: formats the rectangle as text "x y w h" with two decimals. The
     implementation is in DeviceContext.cpp and uses a rotating set of 8 static
     buffers, so the returned pointer is valid until 8 further String() calls.
     @return [EN] pointer to a static formatted string (do not free).
             [RU] указатель на статическую форматированную строку (не освобождать).
[RU] String: форматирует прямоугольник в текст "x y w h" с двумя знаками после
     запятой. Реализация в DeviceContext.cpp использует вращающийся набор из 8
     статических буферов, поэтому указатель годен до 8 следующих вызовов String().
====================
*/
	char * String( void ) const;
// [EN] ToVec4: reinterprets the four floats (x,y,w,h) as a const idVec4 reference
//      (components x,y,z,w); relies on identical memory layout and is unsafe if layout changes.
// [RU] ToVec4: переинтерпретирует четыре float (x,y,w,h) как const-ссылку idVec4
//      (компоненты x,y,z,w); опирается на одинаковую раскладку памяти и небезопасно при её изменении.
	const idVec4& ToVec4() const;

};

// [EN] ToVec4 (inline definition): returns *reinterpret_cast<const idVec4*>(&x);
//      maps rectangle fields to vector components (x,y,w,h -> x,y,z,w) by memory aliasing.
// [RU] ToVec4 (встроенное определение): возвращает *reinterpret_cast<const idVec4*>(&x);
//      сопоставляет поля прямоугольника компонентам вектора (x,y,w,h -> x,y,z,w) через алиасинг памяти.
ID_INLINE const idVec4 &idRectangle::ToVec4() const {
	return *reinterpret_cast<const idVec4 *>(&x);
}


// [EN] operator+= (inline): component-wise addition of a into this; returns *this.
// [RU] operator+= (встроенный): покомпонентное прибавление a к this; возвращает *this.
ID_INLINE idRectangle &idRectangle::operator+=( const idRectangle &a ) {
	x += a.x;
	y += a.y;
	w += a.w;
	h += a.h;

	return *this;
}

// [EN] operator/= (rectangle, inline): component-wise division by a; returns *this.
// [RU] operator/= (прямоугольник, встроенный): покомпонентное деление на a; возвращает *this.
ID_INLINE idRectangle &idRectangle::operator/=( const idRectangle &a ) {
	x /= a.x;
	y /= a.y;
	w /= a.w;
	h /= a.h;

	return *this;
}

// [EN] operator/= (scalar, inline): inva = 1.0f / a (local reciprocal), then each field is
//      multiplied by inva; returns *this. No check for a == 0.
// [RU] operator/= (скаляр, встроенный): inva = 1.0f / a (локальное обратное значение), затем
//      каждое поле умножается на inva; возвращает *this. Проверки a == 0 нет.
ID_INLINE idRectangle &idRectangle::operator/=( const float a ) {
// [EN] inva: reciprocal of divisor a (1.0f / a), so division is done as multiplication.
// [RU] inva: обратное к делителю a (1.0f / a), поэтому деление выполняется умножением.
	float inva = 1.0f / a;
	x *= inva;
	y *= inva;
	w *= inva;
	h *= inva;

	return *this;
}

// [EN] operator-= (inline): component-wise subtraction of a from this; returns *this.
// [RU] operator-= (встроенный): покомпонентное вычитание a из this; возвращает *this.
ID_INLINE idRectangle &idRectangle::operator-=( const idRectangle &a ) {
	x -= a.x;
	y -= a.y;
	w -= a.w;
	h -= a.h;

	return *this;
}

// [EN] operator*= (scalar, inline): multiplies each field by a; returns *this.
// [RU] operator*= (скаляр, встроенный): умножает каждое поле на a; возвращает *this.
ID_INLINE idRectangle &idRectangle::operator*=( const float a ) {
	x *= a;
	y *= a;
	w *= a;
	h *= a;

	return *this;
}


// [EN] operator= (idVec4, inline): x=v.x, y=v.y, w=v.z, h=v.w; returns *this.
// [RU] operator= (idVec4, встроенный): x=v.x, y=v.y, w=v.z, h=v.w; возвращает *this.
ID_INLINE idRectangle &idRectangle::operator=( const idVec4 v ) {
	x = v.x;
	y = v.y;
	w = v.z;
	h = v.w;
	return *this;
}

// [EN] operator== (inline): original expression `x == a.x && y == a.y && w == a.w && a.h`
//      is a bug/quirk (compares a.h as bool instead of h == a.h), preserved unchanged.
// [RU] operator== (встроенный): исходное выражение `x == a.x && y == a.y && w == a.w && a.h`
//      содержит ошибку/особенность (a.h как bool вместо h == a.h), сохранено без изменений.
ID_INLINE int idRectangle::operator==( const idRectangle &a ) const {
	return (x == a.x && y == a.y && w == a.w && a.h);
}

// [EN] operator[] (inline): returns (&x)[index] - field x/y/w/h by index 0..3, unchecked.
// [RU] operator[] (встроенный): возвращает (&x)[index] — поле x/y/w/h по индексу 0..3 без проверки.
ID_INLINE float& idRectangle::operator[]( int index ) {
	return ( &x )[ index ];
}

/*
====================
[EN] idRegion: simple collection (idList) of idRectangle areas used as a union of
     hit-test regions (e.g. per-word text rectangles returned by the device context).
     Contains(x,y) is true if any stored rectangle contains the point. Owned by
     whoever creates it; the class itself only owns its internal rects list.
[RU] idRegion: простая коллекция (idList) прямоугольников idRectangle, используемая
     как объединение областей попадания (например, прямоугольники слов текста из
     контекста устройства). Contains(x,y) истинно, если точка попадает в любой из
     хранимых прямоугольников. Принадлежит создавшему её коду; сам класс владеет
     только внутренним списком rects.
====================
*/
class idRegion {
public:
// [EN] Default constructor: creates an empty region (rects list starts empty).
// [RU] Конструктор по умолчанию: создаёт пустую область (список rects пуст).
	idRegion() { };

// [EN] Empty: removes all rectangles from the region.
// [RU] Empty: удаляет все прямоугольники из области.
	void Empty() {
		rects.Clear();
	}

/*
====================
[EN] Contains: returns true if any rectangle in rects contains point (xt, yt);
     local c is the rectangle count, i is the loop index.
     @param xt [EN] point x coordinate.
                [RU] x-координата точки.
     @param yt [EN] point y coordinate.
                [RU] y-координата точки.
     @return [EN] true if the point hits at least one rectangle.
             [RU] true, если точка попала хотя бы в один прямоугольник.
[RU] Contains: возвращает true, если хоть один прямоугольник из rects содержит точку
     (xt, yt); локальная c — число прямоугольников, i — индекс цикла.
====================
*/
	bool Contains(float xt, float yt) {
// [EN] c: cached number of rectangles in the region (avoids repeated Num() calls).
// [RU] c: закэшированное число прямоугольников области (чтобы не вызывать Num() повторно).
		int c = rects.Num();
// [EN] i: loop index over stored rectangles (0 .. c-1).
// [RU] i: индекс цикла по хранимым прямоугольникам (0 .. c-1).
		for (int i = 0; i < c; i++) {
			if (rects[i].Contains(xt, yt)) {
				return true;
			}
		}
		return false;
	}

/*
====================
[EN] AddRect: appends a new rectangle (x, y, w, h) to the region.
     @param x [EN] left edge x in GUI units.
              [RU] x левого края в единицах GUI.
     @param y [EN] top edge y in GUI units.
              [RU] y верхнего края в единицах GUI.
     @param w [EN] rectangle width.
              [RU] ширина прямоугольника.
     @param h [EN] rectangle height.
              [RU] высота прямоугольника.
[RU] AddRect: добавляет новый прямоугольник (x, y, w, h) в область.
====================
*/
	void AddRect(float x, float y, float w, float h) {
		rects.Append(idRectangle(x, y, w, h));
	}

// [EN] GetRectCount: returns the number of rectangles stored in the region.
// [RU] GetRectCount: возвращает число прямоугольников, хранимых в области.
	int GetRectCount() {
		return rects.Num();
	}

/*
====================
[EN] GetRect: returns a pointer to rectangle number index, or NULL if index is out
     of range [0, Num()). The pointer refers to idList internal storage and becomes
     invalid after adding/removing rectangles.
     @param index [EN] zero-based rectangle index.
                  [RU] индекс прямоугольника (с нуля).
     @return [EN] pointer to the rectangle or NULL.
             [RU] указатель на прямоугольник или NULL.
[RU] GetRect: возвращает указатель на прямоугольник с номером index либо NULL, если
     индекс вне диапазона [0, Num()). Указатель ссылается на внутренний массив idList
     и становится недействительным после добавления/удаления прямоугольников.
====================
*/
	idRectangle *GetRect(int index) {
		if (index >= 0 && index < rects.Num()) {
			return &rects[index];
		}
		return NULL;
	}

protected:

// [EN] rects: the stored rectangles of this region; protected, modified only through Empty/AddRect.
// [RU] rects: хранимые прямоугольники области; protected, изменяется только через Empty/AddRect.
	idList<idRectangle> rects;
};


#endif
