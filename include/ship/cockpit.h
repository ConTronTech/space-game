#pragma once
// 3D Cockpit — fighter canopy style, near 180-degree view
// Minimal frame struts, wide side windows, nose visible below

#include <GL/gl.h>
#include <GL/glu.h>
#include <cmath>

struct Cockpit {
    void init(int w, int h) { (void)w; (void)h; }

    void quad(float x1,float y1,float z1, float x2,float y2,float z2,
              float x3,float y3,float z3, float x4,float y4,float z4,
              float r,float g,float b) {
        glColor3f(r, g, b);
        // Auto-calculate normal from first triangle
        float ux=x2-x1, uy=y2-y1, uz=z2-z1;
        float vx=x3-x1, vy=y3-y1, vz=z3-z1;
        float nx=uy*vz-uz*vy, ny=uz*vx-ux*vz, nz=ux*vy-uy*vx;
        float len=sqrtf(nx*nx+ny*ny+nz*nz);
        if(len>0.0001f){nx/=len;ny/=len;nz/=len;}
        glNormal3f(nx,ny,nz);
        glBegin(GL_QUADS);
        glVertex3f(x1,y1,z1); glVertex3f(x2,y2,z2);
        glVertex3f(x3,y3,z3); glVertex3f(x4,y4,z4);
        glEnd();
    }

    void tri(float x1,float y1,float z1, float x2,float y2,float z2,
             float x3,float y3,float z3, float r,float g,float b) {
        glColor3f(r, g, b);
        float ux=x2-x1, uy=y2-y1, uz=z2-z1;
        float vx=x3-x1, vy=y3-y1, vz=z3-z1;
        float nx=uy*vz-uz*vy, ny=uz*vx-ux*vz, nz=ux*vy-uy*vx;
        float len=sqrtf(nx*nx+ny*ny+nz*nz);
        if(len>0.0001f){nx/=len;ny/=len;nz/=len;}
        glNormal3f(nx,ny,nz);
        glBegin(GL_TRIANGLES);
        glVertex3f(x1,y1,z1); glVertex3f(x2,y2,z2); glVertex3f(x3,y3,z3);
        glEnd();
    }

    void strut(float x1,float y1,float z1, float x2,float y2,float z2,
               float thickness, float r,float g,float b) {
        // Draw a thick line as a thin box along the direction
        float dx=x2-x1, dy=y2-y1, dz=z2-z1;
        float len=sqrtf(dx*dx+dy*dy+dz*dz);
        if(len<0.001f) return;
        float t = thickness * 0.5f;

        // Perpendicular vectors (approximate)
        float px, py, pz;
        if(fabsf(dy) < 0.9f) { px=-dz; py=0; pz=dx; }
        else { px=1; py=0; pz=0; }
        float pl=sqrtf(px*px+py*py+pz*pz);
        px/=pl; py/=pl; pz/=pl;
        px*=t; py*=t; pz*=t;

        float qx=dy*pz-dz*py, qy=dz*px-dx*pz, qz=dx*py-dy*px;
        float ql=sqrtf(qx*qx+qy*qy+qz*qz);
        qx/=ql; qy/=ql; qz/=ql;
        qx*=t; qy*=t; qz*=t;

        glColor3f(r, g, b);
        glBegin(GL_QUADS);
        // Front face
        glVertex3f(x1+px+qx, y1+py+qy, z1+pz+qz);
        glVertex3f(x2+px+qx, y2+py+qy, z2+pz+qz);
        glVertex3f(x2-px+qx, y2-py+qy, z2-pz+qz);
        glVertex3f(x1-px+qx, y1-py+qy, z1-pz+qz);
        // Back face
        glVertex3f(x1-px-qx, y1-py-qy, z1-pz-qz);
        glVertex3f(x2-px-qx, y2-py-qy, z2-pz-qz);
        glVertex3f(x2+px-qx, y2+py-qy, z2+pz-qz);
        glVertex3f(x1+px-qx, y1+py-qy, z1+pz-qz);
        // Top face
        glVertex3f(x1+px+qx, y1+py+qy, z1+pz+qz);
        glVertex3f(x1+px-qx, y1+py-qy, z1+pz-qz);
        glVertex3f(x2+px-qx, y2+py-qy, z2+pz-qz);
        glVertex3f(x2+px+qx, y2+py+qy, z2+pz+qz);
        // Bottom face
        glVertex3f(x1-px+qx, y1-py+qy, z1-pz+qz);
        glVertex3f(x2-px+qx, y2-py+qy, z2-pz+qz);
        glVertex3f(x2-px-qx, y2-py-qy, z2-pz-qz);
        glVertex3f(x1-px-qx, y1-py-qy, z1-pz-qz);
        glEnd();
    }

    // sunDir: direction TO the sun in view space (after camera rotation)
    void draw(float sunDirX = 0, float sunDirY = 0.5f, float sunDirZ = -1.0f,
              float sunR = 1.0f, float sunG = 0.95f, float sunB = 0.9f, float sunInt = 1.0f) {
        glEnable(GL_DEPTH_TEST);
        glDepthMask(GL_TRUE);

        // Dynamic sun lighting on cockpit
        glEnable(GL_LIGHTING);
        glLightModeli(GL_LIGHT_MODEL_TWO_SIDE, GL_TRUE); // light both sides of faces

        // LIGHT0: direct sunlight
        glEnable(GL_LIGHT0);
        float lp[] = {sunDirX, sunDirY, sunDirZ, 0.0f}; // directional
        float ld[] = {sunR * sunInt * 1.0f, sunG * sunInt * 1.0f, sunB * sunInt * 1.0f, 1.0f};
        float la[] = {0.05f, 0.05f, 0.06f, 1.0f}; // low ambient so shadow side stays dark
        glLightfv(GL_LIGHT0, GL_POSITION, lp);
        glLightfv(GL_LIGHT0, GL_DIFFUSE, ld);
        glLightfv(GL_LIGHT0, GL_AMBIENT, la);
        glLightf(GL_LIGHT0, GL_CONSTANT_ATTENUATION, 1.0f);
        glLightf(GL_LIGHT0, GL_LINEAR_ATTENUATION, 0.0f);
        glLightf(GL_LIGHT0, GL_QUADRATIC_ATTENUATION, 0.0f);

        // LIGHT1: bounce/fill light (sun reflected off interior surfaces)
        // Comes from roughly opposite direction but weaker
        glEnable(GL_LIGHT1);
        float fp[] = {-sunDirX, -sunDirY * 0.5f, -sunDirZ, 0.0f};
        float fd[] = {sunR * sunInt * 0.3f, sunG * sunInt * 0.3f, sunB * sunInt * 0.3f, 1.0f};
        float fa[] = {0.0f, 0.0f, 0.0f, 1.0f};
        glLightfv(GL_LIGHT1, GL_POSITION, fp);
        glLightfv(GL_LIGHT1, GL_DIFFUSE, fd);
        glLightfv(GL_LIGHT1, GL_AMBIENT, fa);

        glEnable(GL_COLOR_MATERIAL);
        glColorMaterial(GL_FRONT_AND_BACK, GL_AMBIENT_AND_DIFFUSE);

        // Colors — grey enough to reflect sunlight dynamically
        float hr=0.30f, hg=0.32f, hb=0.35f;   // hull mid-grey
        float sr=0.35f, sg=0.37f, sb=0.40f;   // strut slightly lighter
        float pr=0.22f, pg=0.24f, pb=0.26f;   // panel darker grey

        // ================================================
        // KEY GEOMETRY POINTS (view space)
        // X=right, Y=up, -Z=forward
        //
        // The canopy wraps ~180 degrees. Imagine looking
        // from above: the frame forms a wide U shape.
        //
        // Front console corners
        float cL = -0.9f, cR = 0.9f;   // console left/right X
        float cY = -0.7f;               // console top Y
        float cZ = -2.0f;               // console front Z
        float cBY = -1.1f;              // console bottom Y

        // Side window extends almost behind player
        float sZ = 0.8f;                // how far back sides go
        float sX = 1.8f;                // how far out sides go
        float sTopY = 0.4f;             // side top Y at back
        float sMidY = -0.2f;            // side bottom Y at back

        // Roof
        float rY = 0.6f;                // roof Y
        float rZ = -2.2f;               // roof front Z
        float rBZ = 0.6f;               // roof back Z

        // ================================================
        // CONSOLE / DASHBOARD
        // ================================================
        // Angled console surface
        quad(cL, cY, cZ,  cR, cY, cZ,
             cR+0.3f, cBY+0.1f, -0.3f,  cL-0.3f, cBY+0.1f, -0.3f,
             hr, hg, hb);
        // Console front drop
        quad(cL, cY, cZ,  cL, cBY, cZ,
             cR, cBY, cZ,  cR, cY, cZ,
             hr*0.7f, hg*0.7f, hb*0.7f);
        // Console underside
        quad(cL-0.3f, cBY+0.1f, -0.3f,  cR+0.3f, cBY+0.1f, -0.3f,
             cR, cBY, cZ,  cL, cBY, cZ,
             hr*0.4f, hg*0.4f, hb*0.4f);

        // Left console side panel
        quad(cL, cY, cZ,  cL-0.3f, cBY+0.1f, -0.3f,
             -sX, sMidY, sZ,  -sX, sMidY, -0.5f,
             hr*0.8f, hg*0.8f, hb*0.8f);
        // Right console side panel
        quad(cR+0.3f, cBY+0.1f, -0.3f,  cR, cY, cZ,
             sX, sMidY, -0.5f,  sX, sMidY, sZ,
             hr*0.8f, hg*0.8f, hb*0.8f);

        // Nose removed — clean view through front window

        // ================================================
        // BRIDGE PANEL — connects left and right console side panels
        // Seals the gap between the two sides behind the console
        // ================================================
        // Left side panel inner edge: (cL-0.3, cBY+0.1, -0.3) to (-sX, sMidY, sZ)
        // Right side panel inner edge: (cR+0.3, cBY+0.1, -0.3) to (sX, sMidY, sZ)
        // Connect them:
        quad(cL-0.3f, cBY+0.1f, -0.3f,  cR+0.3f, cBY+0.1f, -0.3f,
             sX, sMidY, sZ,  -sX, sMidY, sZ,
             hr*0.35f, hg*0.35f, hb*0.35f);

        // ================================================
        // REAR WALL — top section only, sealed to sides + roof
        // ================================================
        // Side tops at back: (-sX, sTopY, sZ) and (sX, sTopY, sZ)
        // Roof back corners: (-0.8, rY, rBZ) and (0.8, rY, rBZ)

        // Main back panel: side tops across to each other
        quad(-sX, sMidY, sZ,  sX, sMidY, sZ,
             sX, sTopY, sZ,  -sX, sTopY, sZ,
             hr*0.5f, hg*0.5f, hb*0.5f);

        // Upper back: solid hull triangles connecting back wall → side → roof
        // Left triangle panel: back wall top-left → roof left corner → side top
        tri(-sX, sTopY, sZ,  -0.8f, rY, rBZ,  -sX, sTopY, 0.0f,
            hr*0.45f, hg*0.45f, hb*0.45f);
        // Left upper fill: side top → roof corner → roof edge
        tri(-sX, sTopY, 0.0f,  -0.8f, rY, rBZ,  -0.8f, rY, 0.0f,
            hr*0.42f, hg*0.42f, hb*0.42f);

        // Center back: between roof corners
        quad(-sX, sTopY, sZ,  sX, sTopY, sZ,
             0.8f, rY, rBZ,  -0.8f, rY, rBZ,
             hr*0.45f, hg*0.45f, hb*0.45f);

        // Right triangle panel
        tri(sX, sTopY, sZ,  sX, sTopY, 0.0f,  0.8f, rY, rBZ,
            hr*0.45f, hg*0.45f, hb*0.45f);
        // Right upper fill
        tri(sX, sTopY, 0.0f,  0.8f, rY, 0.0f,  0.8f, rY, rBZ,
            hr*0.42f, hg*0.42f, hb*0.42f);

        // ================================================
        // SIDE BACK SEAL — close the openings on both sides at the rear
        // ================================================
        // Left side: quad from side wall top back to roof back
        quad(-sX, sMidY, sZ,  -sX, sTopY, sZ,
             -0.8f, rY, rBZ,  -sX, sMidY, rBZ,
             hr*0.35f, hg*0.35f, hb*0.35f);
        // Right side
        quad(sX, sTopY, sZ,  sX, sMidY, sZ,
             sX, sMidY, rBZ,  0.8f, rY, rBZ,
             hr*0.35f, hg*0.35f, hb*0.35f);

        // ================================================
        // ROOF — thin strip across the top
        // ================================================
        float roofThick = 0.08f;
        // Main roof beam (front to back, narrow)
        quad(-0.6f, rY, rZ,  0.6f, rY, rZ,
             0.8f, rY, rBZ,  -0.8f, rY, rBZ,
             hr*0.6f, hg*0.6f, hb*0.6f);
        // Roof underside
        quad(-0.6f, rY-roofThick, rZ,  -0.8f, rY-roofThick, rBZ,
             0.8f, rY-roofThick, rBZ,  0.6f, rY-roofThick, rZ,
             hr*0.3f, hg*0.3f, hb*0.3f);

        // ================================================
        // FRAME STRUTS — the structural lines
        // ================================================
        float strutT = 0.06f;

        // Front left A-pillar: from console top-left to roof front-left
        strut(cL, cY, cZ,  -0.6f, rY, rZ, strutT, sr, sg, sb);
        // Front right A-pillar
        strut(cR, cY, cZ,  0.6f, rY, rZ, strutT, sr, sg, sb);

        // Rear struts removed — replaced with hull triangles below

        // Lower diagonal: console edge to side bottom
        strut(cL, cBY, cZ,  -sX, sMidY, sZ, strutT*0.8f, sr*0.8f, sg*0.8f, sb*0.8f);
        strut(cR, cBY, cZ,  sX, sMidY, sZ, strutT*0.8f, sr*0.8f, sg*0.8f, sb*0.8f);

        // Top lateral: roof front corners to side tops
        strut(-0.6f, rY, rZ,  -sX, sTopY, 0.0f, strutT*0.7f, sr*0.9f, sg*0.9f, sb*0.9f);
        strut(0.6f, rY, rZ,  sX, sTopY, 0.0f, strutT*0.7f, sr*0.9f, sg*0.9f, sb*0.9f);

        // Center strut removed — clean unobstructed view

        glDisable(GL_LIGHTING);

        glDisable(GL_LIGHT0);
        glDisable(GL_LIGHT1);
        glLightModeli(GL_LIGHT_MODEL_TWO_SIDE, GL_FALSE);
        glDisable(GL_LIGHTING);
        glDisable(GL_COLOR_MATERIAL);
    }
};
