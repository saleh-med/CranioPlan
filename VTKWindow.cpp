
#include <QApplication>
#include <QVTKOpenGLNativeWidget.h>
#include <QDropEvent>
#include <QDebug>

#include <QToolBar>
#include <QToolButton>
#include <QIcon>
#include <QtSvg>
#include <QFileDialog>
#include  <QLabel>

// VTK
#include <vtkRenderer.h>
#include <vtkSmartPointer.h>
#include <vtkPolyDataMapper.h>
#include <vtkMarchingCubes.h>
#include <vtkVolume16Reader.h>
#include <vtkGenericOpenGLRenderWindow.h>

#include <vtkSmartVolumeMapper.h>
#include <vtkGPUVolumeRayCastMapper.h>

#include <vtkVolumeProperty.h>
#include <vtkVolume.h>
#include <vtkImageData.h>

#include <unordered_map>

#include <gdcmAttribute.h>
#include <gdcmTrace.h>


#include "VTKWindow.hpp"

#include "TransferFunctionDialog.h"

struct Slice
{
    std::string filename;
    std::vector<double> imagePosition;
    int instanceNumber;
};

QIcon SvgIcon(const QString& path, const QSize& size) {
    QPixmap pixmap(size);
    pixmap.fill(Qt::transparent);  // important for transparency

    QSvgRenderer renderer(path);
    QPainter painter(&pixmap);
    renderer.render(&painter);     // render SVG into pixmap
    // Overlay white color using CompositionMode_SourceIn
    painter.setCompositionMode(QPainter::CompositionMode_SourceIn);
    painter.fillRect(pixmap.rect(), Qt::white);
    painter.end();

    return QIcon(pixmap);
}

QToolButton* CreateTool(QString icon, QSize iconSize,QSize buttonSize, QString toolTip)
{
    QToolButton* newTool = new QToolButton();
    newTool->setIcon(SvgIcon(icon, iconSize));
    newTool->setIconSize(iconSize);
    newTool->setFixedSize(buttonSize);
    newTool->setToolButtonStyle(Qt::ToolButtonIconOnly);
    newTool->setToolTip(toolTip);
    return newTool;
}

void AddLabelTo(QWidget* parent, QString labelText)
{
    QWidget* overlay = new QWidget(parent);
    overlay->setAttribute(Qt::WA_TransparentForMouseEvents); // allow mouse events to pass through
    overlay->setAttribute(Qt::WA_NoSystemBackground);
    overlay->setStyleSheet("background: transparent;");
    overlay->setGeometry(parent->rect()); // make it cover the whole VTK widget


    // Create label inside overlay
    QLabel* label = new QLabel(labelText, overlay);
    label->setStyleSheet("color: white; background: transparent; padding: 4px;");
    label->move(10, 10); // position it at top-left, you can adjust
    label->show();
}

VTKWindow::VTKWindow(QWidget* parent) : QMainWindow(parent) {
    setAcceptDrops(true);

    mStacked = new QStackedWidget(this);

    // Create widget
    mVtkWidget = new QVTKOpenGLNativeWidget(mStacked);
    AddLabelTo(mVtkWidget, "VTK renderer");

    mRmWidget = new RayMarchingWidget(mStacked);
    AddLabelTo(mRmWidget, "My renderer");

    mStacked->addWidget(mVtkWidget);
    mStacked->addWidget(mRmWidget);
    
    setCentralWidget(mStacked);
    mStacked->setCurrentWidget(mRmWidget);

    // Create render window and renderer
    mRenderWindow = vtkSmartPointer<vtkGenericOpenGLRenderWindow>::New();
    mRenderer = vtkSmartPointer<vtkRenderer>::New();

    mVtkWidget->setRenderWindow(mRenderWindow);
    mRenderWindow->AddRenderer(mRenderer);

    mRenderer->SetBackground(0.01, 0.01, 0.01);
    mRenderer->SetBackground2(0.05, 0.05, 0.05);
    // renderer->SetBackground2(0.0, 0.1, 0.3);
    mRenderer->GradientBackgroundOn();


    resize(1024, 768);

    // Overlay widget
    mOverlay = new QWidget(this);
    mOverlay->setAttribute(Qt::WA_TransparentForMouseEvents, false);
    mOverlay->setStyleSheet("background: transparent;");
    // overlay->setGeometry(0, 0, vtkWidget->width(), vtkWidget->height());
    mOverlay->setGeometry(0, 0, 500,200);
    std::cout << "Widget width: " << mVtkWidget->width() << std::endl;
    std::cout<< "Widget height: " << mVtkWidget->height() << std::endl;

    mOverlay->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Expanding);
    // Horizontal layout
    QHBoxLayout* hLayout = new QHBoxLayout(mOverlay);
    hLayout->setContentsMargins(10, 10, 10, 0); // top-right margin
    hLayout->setSpacing(5);
    hLayout->setAlignment(Qt::AlignRight | Qt::AlignTop);



    // Add spacer first
    // QSpacerItem* spacer = new QSpacerItem(0, 0, QSizePolicy::Expanding, QSizePolicy::Minimum);
    // hLayout->addItem(spacer);
    qDebug() << QDir(":/assets/icons").exists(); // should be true

    qDebug() << QFile(":/assets/icons/ruler-line.svg").exists(); // should be true
    // Create buttons

    const auto iconSize = QSize(24, 24);
    const auto buttonSize = iconSize + QSize(8,8);

    QToolButton* toggleRendererTool = CreateTool(":/assets/icons/box-3-line.svg",iconSize,buttonSize,"");
    QToolButton* transferFunctionTool = CreateTool(":/assets/icons/palette-fill.svg",iconSize,buttonSize,"");
    QToolButton* importSeriesTool = CreateTool(":/assets/icons/folder-open-line.svg",iconSize,buttonSize,"");

    // Add buttons to layout

    hLayout->addWidget(toggleRendererTool);
    hLayout->addWidget(transferFunctionTool);
    hLayout->addWidget(importSeriesTool);

    connect(toggleRendererTool, &QToolButton::clicked, this, &VTKWindow::onToggleRendererToolClicked);
    connect(transferFunctionTool, &QToolButton::clicked, this, &VTKWindow::onTransferFunctionToolClicked);
    connect(importSeriesTool, &QToolButton::clicked, this, &VTKWindow::onImportToolClicked);


    // Spacer pushes buttons to the right
    // hLayout->addStretch();

    mOverlay->show();
    auto overlayRect = mStacked->rect();
    overlayRect.setHeight(100);
    mOverlay->setGeometry(overlayRect);

    // showFullScreen();
}

void VTKWindow::onToggleRendererToolClicked()
{
    int count = mStacked->count();          // number of widgets (here 2)
    int current = mStacked->currentIndex(); // active widget index

    // Move to the other one
    int next = (current + 1) % count;
    mStacked->setCurrentIndex(next);
    auto overlayRect = mStacked->rect();
    overlayRect.setHeight(100);
    mOverlay->setGeometry(overlayRect);

    if (mStacked->currentWidget() == mRmWidget && mNewVolumeLoaded)
    {
        mRmWidget->LoadVolume(mVolumeData.get());
        mNewVolumeLoaded = false;
    }
}

void VTKWindow::onTransferFunctionToolClicked()
{
    TransferFunctionDialog dlg(this);
    if (! mStops.empty())
        dlg.setStops(mStops);

    if (dlg.exec() == QDialog::Accepted) {
        mStops = dlg.stops();

        if (mVolumeData == nullptr)
            return;

        mColorFunction->RemoveAllPoints();
        mOpacityFunction->RemoveAllPoints();

        for (auto& stop : mStops)
        {
            double low = mVolumeScalarRange[0];
            double high = mVolumeScalarRange[1];
            double value = low + stop.position * (high - low);
            qDebug() << "Point: " <<  value << " Alpha: "<<  stop.alpha;
            mColorFunction->AddRGBPoint(value, stop.color.redF(), stop.color.greenF(), stop.color.blueF());
            mOpacityFunction->AddPoint(value,    stop.alpha);
        }

        mRenderWindow->Render();
    }
}

void VTKWindow::onImportToolClicked()
{
    std::cout << "Import tool Clicked" << std::endl;
    QFileDialog dialog(this, "Select Import Folder");
    dialog.setFileMode(QFileDialog::Directory);
    dialog.setOption(QFileDialog::ShowDirsOnly, true);

    if (dialog.exec() == QDialog::Accepted) {
        QString folder = dialog.selectedFiles().first();
        qDebug() << "Selected folder:" << folder;
        loadData(folder);
    }
}

void VTKWindow::resizeEvent(QResizeEvent* event) {
    QMainWindow::resizeEvent(event); // call base implementation
    mOverlay->setGeometry(mStacked->rect());
    // overlay->setGeometry(stacked->currentWidget()->rect());
}

bool VTKWindow::getTagString(const gdcm::DataSet& ds, const std::vector<gdcm::Tag>::value_type& tag, std::string& value)
{
    if (!ds.FindDataElement(tag)) {
        std::cout << tag << " : (not found)\n";
        return false;
    }

    const gdcm::DataElement& de = ds.GetDataElement(tag);
    const gdcm::ByteValue* bv = de.GetByteValue();

    if (!bv) {
        std::cout << tag << " : (no byte value)\n";
        return false;
    }

    value = std::string(bv->GetPointer(), bv->GetLength());
    return true;
}

// Extract Image Position (0020,0032) as vector of doubles
bool VTKWindow::getImagePosition(const gdcm::DataSet& ds, std::vector<double>& position)
{
    gdcm::Tag tag(0x0020, 0x0032);
    std::string value;
    if (! getTagString(ds, tag, value)) {
        return false;
    }

    // DICOM Image Position is usually "x\y\z"
    position.clear();
    std::stringstream ss(value);
    std::string token;
    while (std::getline(ss, token, '\\')) {
        try {
            position.push_back(std::stod(token));
        } catch (const std::exception& e) {
            std::cerr << "Failed to convert Image Position token '" << token << "' to double\n";
            return false;
        }
    }

    return !position.empty();
}

// Extract Instance Number (0020,0013) as int
bool VTKWindow::getInstanceNumber(const gdcm::DataSet& ds, int& instanceNumber)
{
    gdcm::Tag tag(0x0020, 0x0013);
    std::string value;
    if (!getTagString(ds, tag, value)) {
        return false; // tag not found or empty
    }

    try {
        instanceNumber = std::stoi(value);
    } catch (const std::exception& e) {
        std::cerr << "Failed to convert Instance Number '" << value << "' to int\n";
        return false;
    }

    return true;
}

bool VTKWindow::getInstanceUID(const gdcm::DataSet& ds, std::string& value)
{
    gdcm::Tag seriesTag(0x0020, 0x000E);
    return getTagString(ds, seriesTag, value);
}

bool VTKWindow::getImageSize(const gdcm::DataSet& ds, QSize& size)
{
    const gdcm::Tag rowsTag(0x0028, 0x0010);
    const gdcm::Tag colsTag(0x0028, 0x0011);

    if (!ds.FindDataElement(rowsTag) || !ds.FindDataElement(colsTag)) {
        return false;
    }

    const gdcm::DataElement& rowElem = ds.GetDataElement(rowsTag);
    const gdcm::DataElement& colElem = ds.GetDataElement(colsTag);



    gdcm::Attribute<0x0028,0x0010> rowsAttr;
    rowsAttr.SetFromDataElement(ds.GetDataElement(rowsTag));

    gdcm::Attribute<0x0028,0x0011> colsAttr;
    colsAttr.SetFromDataElement(ds.GetDataElement(colsTag));


    size = QSize(colsAttr.GetValue(), rowsAttr.GetValue());
    return true;
}

bool VTKWindow::getPixelComponents(const gdcm::DataSet& ds, int& pixelComponents)
{
    if (!ds.FindDataElement(gdcm::Tag(0x0028, 0x0002)))
        return false;

    gdcm::Attribute<0x0028,0x0002> attr;
    attr.Set(ds);
    pixelComponents = attr.GetValue(); // usually 1 for grayscale, 3 for RGB

    std::cout << "Samples per pixel: " << pixelComponents << std::endl;
    return true;
}

bool VTKWindow::getPixelBits(const gdcm::DataSet& ds, int& pixelBits)
{
    if (!ds.FindDataElement(gdcm::Tag(0x0028, 0x0100)))
        return false;

    gdcm::Attribute<0x0028,0x0100> attr;
    attr.Set(ds);
    pixelBits = attr.GetValue(); // e.g., 8, 16

    std::cout << "Bits Allocated: " << pixelBits << std::endl;
    return true;
}


bool VTKWindow::getPixelRepresentation(const gdcm::DataSet& ds, int& pixelRepresentation)
{
    if (!ds.FindDataElement(gdcm::Tag(0x0028, 0x0103)))
        return false;

    gdcm::Attribute<0x0028,0x0103> attr;
    attr.Set(ds);
    pixelRepresentation = attr.GetValue();

    return true;
}

bool VTKWindow::getImageOrigin(const gdcm::DataSet& ds, double origin[3])
{
    // ImagePositionPatient tag (0020,0032)
    gdcm::Tag originTag(0x0020, 0x0032);
    if (!ds.FindDataElement(originTag))
        return false;

    gdcm::Attribute<0x0020,0x0032> attr;
    attr.Set(ds);

    // Fill the origin array
    origin[0] = attr.GetValue(0); // X
    origin[1] = attr.GetValue(1); // Y
    origin[2] = attr.GetValue(2); // Z

    return true;
}


bool VTKWindow::getPixelSpacing(const gdcm::DataSet& ds,
                                double& spacingX,
                                double& spacingY,
                                double& spacingZ)
{
    // Pixel Spacing tag (0028,0030)
    gdcm::Tag pixelSpacingTag(0x0028, 0x0030);
    if (!ds.FindDataElement(pixelSpacingTag))
        return false;

    gdcm::Attribute<0x0028,0x0030> attr;
    attr.Set(ds);

    // Pixel Spacing has two values: row spacing (Y) and column spacing (X)
    spacingY = attr.GetValue(0); // usually row spacing
    spacingX = attr.GetValue(1); // usually column spacing

    // Default Z spacing
    spacingZ = 1.0;

    // Try Spacing Between Slices (0018,0088)
    gdcm::Tag spacingBetweenSlicesTag(0x0018, 0x0088);
    if (ds.FindDataElement(spacingBetweenSlicesTag))
    {
        gdcm::Attribute<0x0018,0x0088> attrZ;
        attrZ.Set(ds);
        spacingZ = attrZ.GetValue();
    }
    else
    {
        // Fallback: Slice Thickness (0018,0050)
        gdcm::Tag sliceThicknessTag(0x0018, 0x0050);
        if (ds.FindDataElement(sliceThicknessTag))
        {
            gdcm::Attribute<0x0018,0x0050> attrZ;
            attrZ.Set(ds);
            spacingZ = attrZ.GetValue();
        }
    }

    return true;
}


void VTKWindow::loadData(const QString& path) {
    QFileInfo info(path);
    if (!info.exists()) {
        qWarning() << "Path does not exist:" << path;
        return;
    }

    gdcm::Trace::SetWarning(false);
    gdcm::Trace::SetError(false);
    gdcm::Trace::SetDebug(false);

    if (info.isDir()) {
        // Check if folder contains DICOM files
        // QStringList dicomFiles;
        QDir dir(path);

        std::vector<std::string> files;
        for (const QString& fileName : dir.entryList(QDir::Files))
        {

            QFileInfo fi(dir.filePath(fileName));
            if (!fi.exists()) {
                std::cout << "File does not exist: " << fi.fileName().toStdString() << "\n";
                continue;
            }
            files.push_back(fi.filePath().toStdString());
        }

        // Maps files per instance UID
        std::unordered_map<std::string,std::vector<Slice>> instanceSlicesMap;
        int pixelRepresentation;
        bool pixelRepresentationFound = false;
        int pixelComponents;
        int pixelBits;
        QSize imageSize;

        double spacingX,spacingY,spacingZ;
        double imageOrigin[3];


        for (const std::string& fileName : files) {
            std::string instanceUID = "Unknown";
            std::string patientName = "Unknown";
            int instanceNumber;
            std::vector<double> imagePosition;

            gdcm::Reader reader;
            reader.SetFileName(fileName.c_str());
            if (reader.Read())
            {

                auto ds  = reader.GetFile().GetDataSet();

                if (getInstanceUID(ds,instanceUID))
                    std::cout << "Instance UID : " << instanceUID << std::endl;
                else
                    std::cout << "Instance UID : " << "(Not found)"<< std::endl;


                gdcm::Tag patientNameTag(0x0010, 0x0010); // Patient Name
                if (getTagString(ds, patientNameTag, patientName))
                    std::cout << "Patient name : " << patientName << std::endl;
                else
                    std::cout << "Patient name : " << "(Not found)"<< std::endl;

                bool imagePositionFound = false;
                if ( getImagePosition(ds,imagePosition))
                {
                    std::cout << "Image position : " << imagePosition[0] << " " << imagePosition[1] << " "
                        << imagePosition[2] << std::endl;
                    imagePositionFound = true;
                }else
                    std::cout <<"Image position : " << "(Not found)"<< std::endl;

                bool instanceNumberFound = false;
                if ( getInstanceNumber(ds, instanceNumber))
                {
                    instanceNumberFound = true;
                    std::cout << "Instance number : " << instanceNumber << std::endl;
                } else
                    std::cout << "Instance number : " << "(Not found)"<< std::endl;

                if (!instanceNumberFound && !imagePositionFound)
                {
                    std::cerr << "Instance Number and Image Position data not found, visualization can be wrong." << std::endl;
                }

                if (getImageSize(ds,imageSize))
                    std::cout << "Image size : " << imageSize.width() << "x" << imageSize.height() << std::endl;
                else
                    std::cout << "Image size : " << "(Not found)"<< std::endl;

                if (getPixelRepresentation(ds,pixelRepresentation))
                {
                    std::cout << "Pixel Representation: " << (pixelRepresentation == 0 ? "unsigned" : "signed") << std::endl;
                    pixelRepresentationFound = true;
                }else
                {
                    std::cout << "Pixel representation : " << "(Not found)"<< std::endl;
                    pixelRepresentationFound = false;
                }

                if (getPixelComponents(ds,pixelComponents))
                    std::cout << "Pixel components : " << pixelComponents << std::endl;
                else
                    std::cout << "Pixel components : " << "(Not found)"<< std::endl;

                if (getPixelBits(ds,pixelBits))
                    std::cout << "Pixel bits : " << pixelBits << std::endl;
                else
                    std::cout << "Pixel bits : " << "(Not found)"<< std::endl;

                if (getPixelSpacing(ds,spacingX,spacingY,spacingZ))
                    std::cout << "Pixel spacing : " << spacingX  << "x" << spacingY << "x" << spacingZ << std::endl;
                else
                    std::cout << "Pixel spacing : " << "(Not found)"<< std::endl;

                if (getImageOrigin(ds,imageOrigin))
                    std::cout << "Image origin : " << imageOrigin[0] << "," << imageOrigin[1] << ","
                        << imageOrigin[2] << std::endl;
                else
                    std::cout << "Image origin : " << "(Not found)"<< std::endl;

                instanceSlicesMap[instanceUID].push_back({fileName,imagePosition,instanceNumber});
            }else
            {
                std::cout << "File tags is NOT readable by GDCM: " << fileName <<std::endl;
            }
        }

        for ( auto& keyValuePair: instanceSlicesMap)
        {
            auto& seriesUID = keyValuePair.first;
            auto& seriesSlices = keyValuePair.second;

            std::sort(seriesSlices.begin(), seriesSlices.end(),[](const Slice &a, const Slice &b) {
                if (a.imagePosition.size() == b.imagePosition.size() && a.imagePosition.size() == 3)
                    return a.imagePosition[2] < b.imagePosition[2];
                if (a.instanceNumber != b.instanceNumber)
                    return a.instanceNumber < b.instanceNumber;
                return a.filename < b.filename;
            });
        }

        std::cout << "Found " << instanceSlicesMap.size() << " series." << std::endl;
        for ( auto& keyValuePair: instanceSlicesMap)
        {
            auto& seriesUID = keyValuePair.first;
            auto& seriesSlices = keyValuePair.second;

            unsigned int width = 0;
            unsigned int height = 0;
            unsigned int depth = 0;

            for (auto& slice : seriesSlices)
            {
                auto& filename = slice.filename;
                gdcm::ImageReader imageReader;

                imageReader.SetFileName(filename.c_str());
                if (imageReader.Read())
                {
                    auto pixmap = imageReader.GetPixmap();

                    if (width == 0 && height == 0)
                    {
                        width = pixmap.GetColumns();
                        height = pixmap.GetRows();
                    }else
                    {
                        if (width != pixmap.GetColumns() || height != pixmap.GetRows())
                        {
                            std::cout << "Pixmap size mismatch: " << width << "x" << height << std::endl;
                            throw new std::runtime_error("Pixmap size mismatch");
                        }
                    }

                    depth++;
                }else
                    std::cout << "GDCM: Failed to read the file: " << filename << std::endl;
            }



            vtkNew<vtkImageData> imageData;
            std::cout << "Allocating image data of " << width << "x" << height << "x" << depth;
            imageData->SetDimensions(width, height, depth);
            imageData->SetSpacing(spacingX,spacingY,spacingZ);

            std::cout << "Pixel spacing :" << spacingX << "x" << spacingY << "x" << spacingZ << std::endl;
            imageData->SetOrigin(imageOrigin);
            if (pixelRepresentationFound)
            {
                if (pixelRepresentation == 0) {
                    //It's unsigned
                    if (pixelBits == 8)
                        imageData->AllocateScalars(VTK_UNSIGNED_CHAR,pixelComponents);
                    else if (pixelBits == 16)
                        imageData->AllocateScalars(VTK_UNSIGNED_SHORT,pixelComponents);
                    else if (pixelBits == 32)
                        imageData->AllocateScalars(VTK_UNSIGNED_INT,pixelComponents);
                    else if (pixelBits == 64)
                        imageData->AllocateScalars(VTK_UNSIGNED_LONG,pixelComponents);
                    else
                        throw std::runtime_error("Pixel bits of " + std::to_string(pixelBits) + " are not supported");

                } else {
                    if (pixelBits == 8)
                        imageData->AllocateScalars(VTK_SIGNED_CHAR,pixelComponents);
                    else if (pixelBits == 16)
                        imageData->AllocateScalars(VTK_SHORT,pixelComponents);
                    else if (pixelBits == 32)
                        imageData->AllocateScalars(VTK_INT,pixelComponents);
                    else if (pixelBits == 64)
                        imageData->AllocateScalars(VTK_LONG,pixelComponents);
                    else
                        throw std::runtime_error("Pixel bits of " + std::to_string(pixelBits) + " are not supported");
                }


            }else {
                if (pixelBits == 32)
                    imageData->AllocateScalars(VTK_FLOAT,pixelComponents);
                else if (pixelBits == 64)
                    imageData->AllocateScalars(VTK_DOUBLE,pixelComponents);
                else
                    throw std::runtime_error("Pixel bits of " + std::to_string(pixelBits) + " are not supported");
            }

            // char* vtkBuffer = static_cast<char*>(imageData->GetScalarPointer());
            int i=0;
            for (auto& slice : seriesSlices)
            {
                std::string filename = slice.filename;
                gdcm::ImageReader imageReader;
                imageReader.SetFileName(filename.c_str());
                if (imageReader.Read())
                {
                    auto& pixmap = imageReader.GetPixmap();
                    auto format = pixmap.GetPixelFormat();
                    std::cout << "Format: " << format << std::endl;
                    size_t bytesLength = pixmap.GetBufferLength();



                    char* bytesPointer = new char[bytesLength];

                    if (! pixmap.GetBuffer(bytesPointer))
                    {
                        std::cout << "Failed to fill buffer!" << std::endl;
                    }


                    // size_t sliceSize = width * height * (pixelBits / 8) * pixelComponents;
                    memcpy(imageData->GetScalarPointer(0,0,i),bytesPointer,bytesLength);

                    std::cout << "Copying from " << filename << " to " << "Image at " << i <<" slice." << std::endl;

                    if (width == 0 && height == 0)
                    {
                        width = pixmap.GetColumns();
                        height = pixmap.GetRows();
                    }else
                    {
                        if (width != pixmap.GetColumns() || height != pixmap.GetRows())
                        {
                            std::cout << "Pixmap size mismatch: " << width << "x" << height << std::endl;
                            throw std::runtime_error("Pixmap size mismatch");
                        }
                    }

                    i++;
                }else
                    std::cout << "GDCM: Failed to read the file: " << filename << std::endl;
            }
            imageData->Modified();
            imageData->ComputeBounds();
            loadVolume(imageData);
            return;
        }
    } else if (info.isFile()) {
        // Dropped a single file
    }
}

void VTKWindow::dragEnterEvent(QDragEnterEvent* event) {
    if (event->mimeData()->hasUrls()) {
        event->acceptProposedAction();
    }
}

void VTKWindow::dropEvent(QDropEvent* event)  {
    auto urls = event->mimeData()->urls();
    if (urls.isEmpty()) return;

    QString path = urls.first().toLocalFile();
    qDebug() << "Dropped path:" << path;
    loadData(path);
}


void VTKWindow::GenerateNormalizedVolume(vtkSmartPointer<vtkImageData> imageData)
{
    mVolumeData = std::make_unique<VolumeData>();

    int nx = imageData->GetDimensions()[0];
    int ny = imageData->GetDimensions()[1];
    int nz = imageData->GetDimensions()[2];

    double sx,sy,sz;
    imageData->GetSpacing(sx,sy,sz);

    double ox,oy,oz;
    imageData->GetOrigin(ox,oy,oz);
    // Correct allocation: number of voxels, not multiplied by sizeof(float)

    mVolumeData->dimension[0] = nx;
    mVolumeData->dimension[1] = ny;
    mVolumeData->dimension[2] = nz;

    mVolumeData->spacing[0] = sx;
    mVolumeData->spacing[1] = sy;
    mVolumeData->spacing[2] = sz;

    mVolumeData->origin[0] = ox;
    mVolumeData->origin[1] = oy;
    mVolumeData->origin[2] = oz;

    mVolumeData->voxels = std::vector<float>(nx * ny * nz);


    imageData->GetScalarRange(mVolumeScalarRange);
    std::cout << "Scalar range: " << mVolumeScalarRange[0] << " to " << mVolumeScalarRange[1] << std::endl;


    for (int z = 0; z < nz; ++z) {
        for (int y = 0; y < ny; ++y) {
            for (int x = 0; x < nx; ++x) {
                // Get scalar value at voxel (x,y,z)
                double scalarValue = imageData->GetScalarComponentAsDouble(x, y, z, 0);

                // Normalize to [0,1]
                float normalized = static_cast<float>(
                    (scalarValue - mVolumeScalarRange[0]) / (mVolumeScalarRange[1] - mVolumeScalarRange[0])
                );

                // Clamp to [0,1] in case of numerical issues
                if (normalized < 0.0f) normalized = 0.0f;
                if (normalized > 1.0f) normalized = 1.0f;

                // Compute linear index
                int idx = z * (nx * ny) + y * nx + x;
                mVolumeData->voxels[idx] = normalized;
            }
        }
    }
}

void VTKWindow::loadVolume(vtkSmartPointer<vtkImageData> imageData) {
    std::cout << "Loading the volume" << std::endl;

    int* dims = imageData->GetDimensions();
    double* spacing = imageData->GetSpacing();
    std::cout << "Dims: " << dims[0] << " " << dims[1] << " " << dims[2] << std::endl;
    std::cout << "Spacing: " << spacing[0] << " " << spacing[1] << " " << spacing[2] << std::endl;

    try {
        // Volume mapper
        vtkSmartPointer<vtkSmartVolumeMapper> volumeMapper =
            vtkSmartPointer<vtkSmartVolumeMapper>::New();
        // vtkSmartPointer<vtkGPUVolumeRayCastMapper> volumeMapper =
        //     vtkSmartPointer<vtkGPUVolumeRayCastMapper>::New();
        volumeMapper->SetInputData(imageData);

        // Volume property (color + opacity)
        vtkSmartPointer<vtkVolumeProperty> volumeProperty =
            vtkSmartPointer<vtkVolumeProperty>::New();
        // volumeProperty->ShadeOn();
        volumeProperty->SetInterpolationTypeToLinear();
        // volumeProperty->SetAmbient(0.2);           // ambient light
        // volumeProperty->SetDiffuse(0.5);           // diffuse reflection
        volumeProperty->SetSpecular(0.3);          // specular highlights


        mNewVolumeLoaded = true;
        GenerateNormalizedVolume(imageData);

        if (mStacked->currentWidget() == mRmWidget)
        {
            mRmWidget->LoadVolume(mVolumeData.get());
            mRmWidget->update();
            mNewVolumeLoaded = false;
            auto overlayRect = mStacked->rect();
            overlayRect.setHeight(100);
            mOverlay->setGeometry(overlayRect);
        }




        /// Air (black)
        mColorFunction->AddRGBPoint(0,    0.0, 0.0, 0.0);

        // Fat (light yellow, near white)
        mColorFunction->AddRGBPoint(100,  0.95, 0.95, 0.7);


        // Soft tissue (reddish flesh tone)
        mColorFunction->AddRGBPoint(250,  0.9, 0.6, 0.6);

        // Bone (white)
        mColorFunction->AddRGBPoint(1000, 0.93, 0.93, 0.93);
        mColorFunction->AddRGBPoint(2957, 0.98, 0.98, 0.98);



        volumeProperty->SetColor(mColorFunction);



        // Air transparent
        mOpacityFunction->AddPoint(0,    0.0);

        // Fat semi-transparent
        mOpacityFunction->AddPoint(100,  0.01);

        // Soft tissue visible
        mOpacityFunction->AddPoint(250,  0.5);

        // Bone opaque
        mOpacityFunction->AddPoint(1000, 0.8);
        mOpacityFunction->AddPoint(2957, 1.0);


        volumeProperty->SetScalarOpacity(mOpacityFunction);

        // Volume actor
        mVolume =
            vtkSmartPointer<vtkVolume>::New();
        mVolume->SetMapper(volumeMapper);
        mVolume->SetProperty(volumeProperty);

        mRenderer->RemoveAllViewProps();
        mRenderer->AddVolume(mVolume);
        mRenderer->ResetCamera();
        mRenderWindow->Render();
    } catch (...) {
        std::cout << "Failed to load volume" << std::endl;
        qWarning() << "Failed to display the volume:" ;
        return;
    }
    // vtkSmartPointer<vtkCubeSource> cube = vtkSmartPointer<vtkCubeSource>::New();
    // vtkSmartPointer<vtkPolyDataMapper> mapper = vtkSmartPointer<vtkPolyDataMapper>::New();
    // mapper->SetInputConnection(cube->GetOutputPort());
    // vtkSmartPointer<vtkActor> actor = vtkSmartPointer<vtkActor>::New();
    // actor->SetMapper(mapper);
    //
    // renderer->RemoveAllViewProps();
    // renderer->AddActor(actor);
    // renderWindow->Render();
}
