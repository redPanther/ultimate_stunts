/***************************************************************************
                          dashboard.cpp  -  A dashboard for cars etc.
                             -------------------
    begin                : ma jan 30 2006
    copyright            : (C) 2006 by CJP
    email                : cornware-cjp@users.sourceforge.net
 ***************************************************************************/

/***************************************************************************
 *                                                                         *
 *   This program is free software; you can redistribute it and/or modify  *
 *   it under the terms of the GNU General Public License as published by  *
 *   the Free Software Foundation; either version 2 of the License, or     *
 *   (at your option) any later version.                                   *
 *                                                                         *
 ***************************************************************************/

#include <cstdio>
#include <cmath>
#include "pi.h"

#include <GL/gl.h>

#include <libintl.h>
#define _(String) gettext (String)

#include "font.h"
#include "console.h"
#include "uidraw.h"

#include "world.h"
#include "graphicworld.h"
#include "car.h"
#include "carinput.h"

#include "dashboard.h"

CDashboard::CDashboard(CGraphicWorld *manager, unsigned int movObjID)
{
	m_MovObjID = movObjID;
	m_GraphicWorld = manager;

	//Default: all NULL
	m_BackgroundTexture = nullptr;
	m_CrashBackgroundTexture = nullptr;
	m_CrashTexture = nullptr;
	m_RPMGaugeTex = nullptr;
	m_SteerTexture = nullptr;
	m_VelGaugeTex = nullptr;

	CMovingObject *mo = theWorld->getMovingObject(movObjID);
	if(mo->getType() == CMessageBuffer::car)
	{
		m_Info = ((CCar *)mo)->m_Dashboard;

		if(m_Info.background_tex != "")
		{
			m_BackgroundTexture =
				(CTexture *)(manager->getObject(CDataObject::eTexture,
				manager->loadObject(
					m_Info.background_tex, CParamList(), CDataObject::eTexture)
				));

			//Get rid of texture repeating artifact
			m_BackgroundTexture->draw();
			glTexParameterf( GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP );
			glTexParameterf( GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP );
		}

		if(m_Info.crash_background_tex == "")
		{
			m_CrashBackgroundTexture = m_BackgroundTexture;
		}
		else
		{
			m_CrashBackgroundTexture =
				(CTexture *)(manager->getObject(CDataObject::eTexture,
				manager->loadObject(
					m_Info.crash_background_tex, CParamList(), CDataObject::eTexture)
				));

			//Get rid of texture repeating artifact
			m_CrashBackgroundTexture->draw();
			glTexParameterf( GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP );
			glTexParameterf( GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP );
		}

		if(m_Info.crash_tex != "")
		{
			m_CrashTexture = 
				(CTexture *)(manager->getObject(CDataObject::eTexture,
				manager->loadObject(
					m_Info.crash_tex, CParamList(), CDataObject::eTexture)
				));
		}

		if(m_Info.steer_tex != "")
		{
			m_SteerTexture = 
				(CTexture *)(manager->getObject(CDataObject::eTexture,
				manager->loadObject(
					m_Info.steer_tex, CParamList(), CDataObject::eTexture)
				));
		}

		if(m_Info.analog_vel_tex != "")
		{
			m_VelGaugeTex = 
				(CTexture *)(manager->getObject(CDataObject::eTexture,
				manager->loadObject(
					m_Info.analog_vel_tex, CParamList(), CDataObject::eTexture)
				));
		}

		if(m_Info.analog_rpm_tex != "")
		{
			m_RPMGaugeTex = 
				(CTexture *)(manager->getObject(CDataObject::eTexture,
				manager->loadObject(
					m_Info.analog_rpm_tex, CParamList(), CDataObject::eTexture)
				));
		}
	}
}

CDashboard::~CDashboard()
{
}

void CDashboard::draw(unsigned int w, unsigned int h, eShowMode mode)
{
	CMovingObject *theObj = theWorld->getMovingObject(m_MovObjID);
	if(theObj->getType() != CMessageBuffer::car) return;

	CCar *theCar = (CCar *)theObj;
	bool crashed = theCar->m_RuleStatus.state == CCarRuleStatus::eCrashed;

	if(mode == eFull && crashed && m_CrashTexture != nullptr)
	{
		m_CrashTexture->draw();

		glBegin(GL_QUADS);
		glTexCoord2f(0,0);
		glVertex2f(0,0);
		glTexCoord2f(1,0);
		glVertex2f(w,0);
		glTexCoord2f(1,1);
		glVertex2f(w,h);
		glTexCoord2f(0,1);
		glVertex2f(0,h);
		glEnd();
	}

	//Switch from full to timer mode at a certain aspect ratio
	if(mode == eFull && h < 0.6*w)
		mode = eGauges;

	glPushMatrix();
	glScalef(w, w, 1.0);

	//The background
	CTexture *background = m_BackgroundTexture;
	if(crashed) background = m_CrashBackgroundTexture;
	if(mode == eFull && background != nullptr)
	{
		background->draw();

		glBegin(GL_QUADS);
		glTexCoord2f(0,0);
		glVertex2f(0,0);
		glTexCoord2f(1,0);
		glVertex2f(1,0);
		glTexCoord2f(1,1);
		glVertex2f(1,m_Info.background_hth);
		glTexCoord2f(0,1);
		glVertex2f(0,m_Info.background_hth);
		glEnd();
	}

	//Analog meters:
	if(m_Info.analog_vel_pos.abs2() > 0.01)
	{
		float x = m_Info.analog_vel_pos.x;
		float y = m_Info.analog_vel_pos.y;
		float r = m_Info.analog_vel_rad;

		if(mode != eFull)
		{
			x = 0.1;
			y = 0.1;
			r = 0.07;
		}

		if(m_VelGaugeTex != nullptr)
		{

			m_VelGaugeTex->draw();

			glBegin(GL_QUADS);
			glTexCoord2f(0,0);
			glVertex2f(x-r,y-r);
			glTexCoord2f(1,0);
			glVertex2f(x+r,y-r);
			glTexCoord2f(1,1);
			glVertex2f(x+r,y+r);
			glTexCoord2f(0,1);
			glVertex2f(x-r,y+r);
			glEnd();
		}

		float needle_angle =
			m_Info.analog_vel_an0 +
			(m_Info.analog_vel_an1 - m_Info.analog_vel_an0) *
			theCar->m_Velocity.abs() / m_Info.analog_vel_max;

		needle_angle *= (M_PI/180.0); //to radians

		float xend = x + 0.8*r * sin(needle_angle);
		float yend = y + 0.8*r * cos(needle_angle);

		glColor3f(1,0,0);
		glBindTexture(GL_TEXTURE_2D, 0); //no texture
		glBegin(GL_LINES);
		glVertex2f(x,y);
		glVertex2f(xend,yend);
		glEnd();
		glColor3f(1,1,1);
	}

	//printf("Velocity: %.f km/h\n", theCar->m_Velocity.abs() * 3.6);
	//printf("RPM: %.f RPM\n", theCar->m_Engine.m_MainAxisW * theCar->m_Engine.getGearRatio() * 9.54929);


	if(m_Info.analog_rpm_pos.abs2() > 0.01)
	{
		float x = m_Info.analog_rpm_pos.x;
		float y = m_Info.analog_rpm_pos.y;
		float r = m_Info.analog_rpm_rad;

		if(mode != eFull)
		{
			x = 0.9;
			y = 0.1;
			r = 0.07;
		}

		if(m_RPMGaugeTex != nullptr)
		{
			m_RPMGaugeTex->draw();

			glBegin(GL_QUADS);
			glTexCoord2f(0,0);
			glVertex2f(x-r,y-r);
			glTexCoord2f(1,0);
			glVertex2f(x+r,y-r);
			glTexCoord2f(1,1);
			glVertex2f(x+r,y+r);
			glTexCoord2f(0,1);
			glVertex2f(x-r,y+r);
			glEnd();
		}

		float engineRPS = theCar->m_Engine.m_MainAxisW * theCar->m_Engine.getGearRatio();

		float needle_angle =
			m_Info.analog_rpm_an0 +
			(m_Info.analog_rpm_an1 - m_Info.analog_rpm_an0) *
			engineRPS / m_Info.analog_rpm_max;

		needle_angle *= (M_PI/180.0); //to radians

		float xend = x + 0.8*r * sin(needle_angle);
		float yend = y + 0.8*r * cos(needle_angle);

		glColor3f(1,0,0);
		glBindTexture(GL_TEXTURE_2D, 0); //no texture
		glBegin(GL_LINES);
		glVertex2f(x,y);
		glVertex2f(xend,yend);
		glEnd();
		glColor3f(1,1,1);
	}

	//The steer
	if(mode == eFull && m_SteerTexture != nullptr)
	{
		float r = m_Info.steer_rad;

		glPushMatrix();
		glTranslatef(m_Info.steer_pos.x, m_Info.steer_pos.y, 0.0);
		glRotatef(-m_Info.steer_ang * theCar->m_DesiredSteering,  0.0,0.0,1.0);

		m_SteerTexture->draw();

		glBegin(GL_QUADS);
		glTexCoord2f(0,0);
		glVertex2f(-r,-r);
		glTexCoord2f(1,0);
		glVertex2f(r,-r);
		glTexCoord2f(1,1);
		glVertex2f(r,r);
		glTexCoord2f(0,1);
		glVertex2f(-r,r);
		glEnd();

		glPopMatrix();
	}

	glPopMatrix();

	theConsoleFont->enable();

	//The message in the middle:
	CString message;
	float msgAlpha = 1.0;
	if(theObj->m_IncomingMessages.size() > 0)
	{
		//remove all messages but the last:
		if(theObj->m_IncomingMessages.size() > 1)
		{
			theObj->m_IncomingMessages[0] = theObj->m_IncomingMessages.back();
			theObj->m_IncomingMessages.resize(1); //delete all messages except the last
		}

		float racingTime = theWorld->m_LastTime;
		float msgAge = racingTime - theObj->m_IncomingMessages[0].m_SendTime;
		float maxAge = 1.0 + 0.1 * theObj->m_IncomingMessages[0].m_Message.length();
		float fadeAge = 1.0;

		/*
		printf("msg \"%s\" age = %.2f - %.2f = %.2f\n",
			theObj->m_IncomingMessages[0].m_Message.c_str(),
			racingTime, theObj->m_IncomingMessages[0].m_SendTime, msgAge);
		*/

		if(msgAge < maxAge)
		{
			message = theObj->m_IncomingMessages[0].m_Message;

			msgAge = msgAge - maxAge + fadeAge;
			if(msgAge > 0.0)
			{
				msgAlpha = 1.0 - msgAge / fadeAge;
			}
		}
		else
		{
			theObj->m_IncomingMessages.clear(); //also delete the last message
		}
	}

	if(message.length() > 0)
	{
		float size = 2.0; //character size
		glPushMatrix();
		glTranslatef(
			0.5*(w - message.length() * size * theConsoleFont->getFontW()),
			0.5*(h + theConsoleFont->getFontH()),
			0);
		glScalef(size,size,size);
		glColor4f(1,1,1,msgAlpha);
		theConsoleFont->drawString(message);
		glColor4f(1,1,1,1);
		glPopMatrix();
	}

	//The time
	if(theWorld->m_LastTime > 0.0)
	{
		CString time = CString().fromTime(theWorld->m_LastTime);

		float size = 2.0; //character size
		glPushMatrix();
		glTranslatef(
			0.5*(w - time.length() * size * theConsoleFont->getFontW()),
			h - 2.5*theConsoleFont->getFontH(),
			0);
		glScalef(size,size,size);
		theConsoleFont->drawString(time);
		glPopMatrix();
	}

	theConsoleFont->disable();

	drawDamage(w, h, theCar->m_RuleStatus);
	if(theCar->m_HasGhostDelta) drawGhostDelta(w, h, theCar->m_GhostDelta);

	//The map
	if(m_GraphicWorld->m_DrawMap)
	{
		glPushMatrix();
		glTranslatef(0.79*w, h - 0.01*w, 0);
	
		glBindTexture(GL_TEXTURE_2D, 0); //no texture

		glPushMatrix();
		glTranslatef(1,1,0);
		glScalef(0.2*w,-0.2*w, 1.0);
		glColor3f(0.25,0.25,0.25);
		m_GraphicWorld->drawTrackMap();
		glPopMatrix();

		glScalef(0.2*w,-0.2*w, 1.0);
		glColor3f(1,1,1);
		m_GraphicWorld->drawTrackMap();

		glPointSize(4.0);
		glBegin(GL_POINTS);

		unsigned int num_objs = theWorld->getNumObjects(CDataObject::eMovingObject);
		for(unsigned int i=0; i < num_objs; i++)
		{
			CVector pos = theWorld->getMovingObject(i)->m_Position;
			pos *= 1.0/TILESIZE;

			if(i == m_MovObjID)
				{glColor3f(1,0,0);}
			else if(theWorld->getMovingObject(i)->m_Ghost)
				{glColor3f(0.7,0.9,1);}
			else
				{glColor3f(0,0,1);}

			glVertex2f(pos.x, pos.z);
		}

		glEnd();
		glPointSize(1.0);

		glPopMatrix();

		glColor3f(1,1,1);
	}
}

void CDashboard::drawDamage(unsigned int w, unsigned int h, const CCarRuleStatus &status)
{
	bool crashed = status.state == CCarRuleStatus::eCrashed;

	//Without damage, only show it if it can appear bit by bit
	bool gradual = status.m_DamageModel != nullptr &&
		status.m_DamageModel->wreckSpeed > status.m_DamageModel->minSpeed;
	if(!gradual && !crashed && status.m_Damage <= 0.0) return;

	float unit = h / 600.0;
	if(w / 800.0 < unit) unit = w / 800.0;
	if(unit < 0.7) unit = 0.7; //split screen

	float barW = 130.0*unit, barH = 9.0*unit, border = 2.0*unit;
	float x = 0.5*(w - barW), y = h - 2.5*theConsoleFont->getFontH() - 32.0*unit;

	//From green via yellow to red
	float damage = status.m_Damage < 1.0 ? status.m_Damage : 1.0;
	SUIColor color(damage < 0.5 ? 2.0*damage : 1.0, damage < 0.5 ? 0.8 : 1.6*(1.0-damage), 0.1);

	uiBegin();
	uiRoundRect(x - border, y - border, barW + 2.0*border, barH + 2.0*border, barH,
		SUIColor(0.0, 0.0, 0.0, 0.55));
	uiRoundRect(x, y, barW * damage, barH, barH, color);
	uiText(0.5*w, y + barH + 9.0*unit, 11.0*unit, _("Damage"), SUIColor(1.0, 1.0, 1.0, 0.9), eUICenter);
	if(crashed)
		uiText(0.5*w, y - 24.0*unit, 26.0*unit, _("Wrecked!"), SUIColor(1.0, 0.25, 0.15), eUICenter);
	uiEnd();
}

void CDashboard::drawGhostDelta(unsigned int w, unsigned int h, float delta)
{
	float unit = h / 600.0;
	if(w / 800.0 < unit) unit = w / 800.0;
	if(unit < 0.7) unit = 0.7; //split screen

	CString text;
	text.format("%s %+.2f", 80, _("Ghost"), delta);
	SUIColor color = delta <= 0.0 ? SUIColor(0.35, 1.0, 0.45) : SUIColor(1.0, 0.45, 0.35);

	//To the left of the time
	float size = 15.0*unit, width = uiTextWidth(text, size) + 16.0*unit;
	float x = 0.5*w - 90.0*unit - width, y = h - 2.0*theConsoleFont->getFontH();
	uiBegin();
	uiRoundRect(x, y - 0.8*size, width, 1.6*size, 5.0*unit, SUIColor(0.0, 0.0, 0.0, 0.45));
	uiText(x + 0.5*width, y, size, text, color, eUICenter);
	uiEnd();
}
