/***************************************************************************
                          carradio.cpp  -  Shows the title of a new song
                             -------------------
    copyright            : (C) 2026 by the Ultimate Stunts developers
 ***************************************************************************/

/***************************************************************************
 *                                                                         *
 *   This program is free software; you can redistribute it and/or modify  *
 *   it under the terms of the GNU General Public License as published by  *
 *   the Free Software Foundation; either version 2 of the License, or     *
 *   (at your option) any later version.                                   *
 *                                                                         *
 ***************************************************************************/



#include <algorithm>
#include <cmath>

#include "SDL.h"

#include "carradio.h"
#include "uidraw.h"
#include "usgl.h"

#define SLIDE_TIME 0.45 //s
#define WAIT_TIME 1.6 //before the text moves
#define READ_TIME 3.2 //after that
#define COLUMNS 108 //18 letters
#define SPEED 34.0 //columns/s

void CCarRadio::show(const SSongInfo &song, const CString &source)
{
	m_Text = song.getText();
	if(!getDotText(m_Text, m_Dots)) m_Dots.clear();
	m_Source = source;
	m_StartTime = SDL_GetTicks();
	m_Visible = true;
}

float CCarRadio::getScrollTime() const
{
	return m_Dots.size() > COLUMNS ? (m_Dots.size() - COLUMNS) / SPEED : 0.0;
}

void CCarRadio::draw(float middle, float bottom)
{
	if(!m_Visible) return;
	const float time = 0.001 * (SDL_GetTicks() - m_StartTime), leave = SLIDE_TIME + WAIT_TIME + getScrollTime() + READ_TIME;
	if(time > leave + SLIDE_TIME)
	{
		m_Visible = false;
		return;
	}
	float in = std::clamp(std::min(time, leave + (float)SLIDE_TIME - time) / (float)SLIDE_TIME, 0.0f, 1.0f);
	in = in * in * (3.0 - 2.0 * in);

	const float u = uiUnit(), w = 288.0 * u, h = 64.0 * u;
	const float x = middle - 0.5 * w, y = bottom + 10.0 * u - (1.0 - in) * (bottom + h + 14.0 * u);
	const SUIColor light(0.42, 1.0, 0.72), off(0.09, 0.20, 0.17), label(0.62, 0.65, 0.68);
	uiBeginOverlay();

	//The front, with a bit of light from above
	uiRoundRect(x - 2.0 * u, y - 2.0 * u, w + 4.0 * u, h + 4.0 * u, 7.0 * u, SUIColor(0.02, 0.02, 0.02, 0.9));
	uiRoundRect(x, y, w, h, 5.0 * u, SUIColor(0.17, 0.17, 0.18));
	uiRoundRect(x + 1.5 * u, y + 0.5 * h, w - 3.0 * u, 0.5 * h - 1.5 * u, 4.0 * u, SUIColor(0.20, 0.20, 0.21));

	//The knob for the volume
	const float kx = x + 24.0 * u, ky = y + 0.55 * h, r = 15.0 * u;
	uiRoundRect(kx - r - 1.5 * u, ky - r - 1.5 * u, 2.0 * r + 3.0 * u, 2.0 * r + 3.0 * u, 2.0 * r, SUIColor(0.05, 0.05, 0.05));
	uiRoundRect(kx - r, ky - r, 2.0 * r, 2.0 * r, r, SUIColor(0.30, 0.30, 0.32));
	uiRoundRect(kx - 0.78 * r, ky - 0.78 * r, 1.56 * r, 1.56 * r, r, SUIColor(0.12, 0.12, 0.13));
	uiPolygon({kx - 0.55f * r, ky + 0.35f * r, kx - 0.35f * r, ky + 0.20f * r, kx - 0.25f * r, ky + 0.35f * r, kx - 0.45f * r, ky + 0.55f * r}, light);

	//The display
	const float dx = x + 48.0 * u, dw = w - 56.0 * u, dy = y + 19.0 * u, dh = h - 25.0 * u;
	uiRoundRect(dx - 1.5 * u, dy - 1.5 * u, dw + 3.0 * u, dh + 3.0 * u, 3.0 * u, SUIColor(0.04, 0.04, 0.04));
	uiRoundRect(dx, dy, dw, dh, 2.0 * u, SUIColor(0.03, 0.09, 0.08));

	const float small = 7.5 * u, line = dy + dh - 6.5 * u;
	uiTextFit(dx + 5.0 * u, line, small, m_Source, light, dw - 80.0 * u);
	//The bars only look like the music
	const int bars = 11, steps = 5;
	for(int i = 0; i < bars; i++)
	{
		const float t = 0.001 * SDL_GetTicks();
		const int level = int(steps * (0.30 + 0.45 * fabsf(sinf(2.6 * t + 1.9 * i)) + 0.35 * fabsf(sinf(7.7 * t + 0.8 * i))));
		for(int j = 0; j < steps; j++)
			uiRoundRect(dx + dw - (bars - i) * 5.2 * u - 3.0 * u, line - 4.4 * u + j * 2.0 * u, 4.2 * u, 1.4 * u, 0.0, j < level ? light : off);
	}

	const float dot = (dw - 10.0 * u) / COLUMNS, low = dy + 5.0 * u;
	if(m_Dots.empty()) uiTextFit(dx + 5.0 * u, low + 3.5 * dot, 8.0 * dot, m_Text, light, dw - 10.0 * u);
	else
	{
		const float moved = std::clamp((time - (float)(SLIDE_TIME + WAIT_TIME)) * (float)SPEED, 0.0f, std::max(0.0f, float(m_Dots.size()) - COLUMNS));
		const unsigned int first = int(moved); //whole dots, like the real ones
		glBindTexture(GL_TEXTURE_2D, 0);
		glBegin(GL_QUADS);
		for(unsigned int i = 0; i < COLUMNS; i++)
		{
			const uint8_t column = first + i < m_Dots.size() ? m_Dots[first + i] : 0;
			for(int j = 0; j < 7; j++)
			{
				const SUIColor &c = (column >> j) & 1 ? light : off;
				const float px = dx + 5.0 * u + i * dot, py = low + (6 - j) * dot, size = 0.80 * dot;
				glColor4f(c.r, c.g, c.b, (column >> j) & 1 ? 1.0 : 0.55);
				glVertex2f(px, py);
				glVertex2f(px + size, py);
				glVertex2f(px + size, py + size);
				glVertex2f(px, py + size);
			}
		}
		glEnd();
	}

	//The buttons below it
	for(int i = 0; i < 6; i++)
	{
		const float bw = (dw - 5.0 * 4.0 * u) / 6.0, bx = dx + i * (bw + 4.0 * u);
		uiRoundRect(bx, y + 4.5 * u, bw, 10.0 * u, 2.0 * u, SUIColor(0.07, 0.07, 0.08));
		uiText(bx + 0.5 * bw, y + 9.5 * u, 7.0 * u, CString(i + 1), label, eUICenter);
	}
	uiEndOverlay();
}
