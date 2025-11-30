# CranioPlan

**CranioPlan: Skull and facial surgery planning application**

CranioPlan is a Windows application built with Qt for **visualizing and planning craniofacial surgeries**. It features interactive 3D rendering, customizable transfer functions, and a streamlined workflow for importing medical image series.
I didn't used ITK to have full control on importing files. 
---

## Screenshot

![CranioPlan Screenshot](Screenshot.jpg)  

---

## Features Implemented

- Import medical image series from folders
- Custom raymarching renderer
- VTK renderer integration
- Transfer functions editor for color and opacity
- Drag & Drop folders for quick visualization

---

## TODO / Future Improvements
- Trapezoids load and save
- Cinematic rendering
- Advanced segmentation tools
- Surgical planning tools (cutting, measurements, annotations)
- Multi-modal image support (CT + MRI fusion)
- Export 3D models for printing
- Improved UI/UX and performance optimizations

---

## Installation

1. Clone the repository:
   ```bash
   git clone https://github.com/mrsaleh/CranioPlan.git
2. You need VTK , Qt 6.0 , OSPRray and rkcommon , and GDCM for importing files
