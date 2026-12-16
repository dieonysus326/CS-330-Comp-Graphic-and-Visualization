///////////////////////////////////////////////////////////////////////////////
// scenemanager.cpp
// ============
// manage the loading and rendering of 3D scenes
//
//  AUTHOR: Brian Battersby - SNHU Instructor / Computer Science
//	Created for CS-330-Computational Graphics and Visualization, Nov. 1st, 2023
///////////////////////////////////////////////////////////////////////////////

#include "SceneManager.h"

#ifndef STB_IMAGE_IMPLEMENTATION
#define STB_IMAGE_IMPLEMENTATION
#include "stb_image.h"
#endif

#include <glm/gtx/transform.hpp>
#include <cmath>
#include <string>

// declaration of global variables
namespace
{
	const char* g_ModelName = "model";
	const char* g_ColorValueName = "objectColor";
	const char* g_TextureValueName = "objectTexture";
	const char* g_UseTextureName = "bUseTexture";
	const char* g_UseLightingName = "bUseLighting";
}

/***********************************************************
 *  SceneManager()
 *
 *  The constructor for the class
 ***********************************************************/
SceneManager::SceneManager(ShaderManager* pShaderManager)
{
	m_pShaderManager = pShaderManager;
	m_basicMeshes = new ShapeMeshes();
	// no textures are loaded until PrepareScene() runs
	m_loadedTextures = 0;
}

/***********************************************************
 *  ~SceneManager()
 *
 *  The destructor for the class
 ***********************************************************/
SceneManager::~SceneManager()
{
	// free the texture memory on the graphics card
	DestroyGLTextures();

	m_pShaderManager = NULL;
	delete m_basicMeshes;
	m_basicMeshes = NULL;
}

/***********************************************************
 *  CreateGLTexture()
 *
 *  This method is used for loading textures from image files,
 *  configuring the texture mapping parameters in OpenGL,
 *  generating the mipmaps, and loading the read texture into
 *  the next available texture slot in memory.
 ***********************************************************/
bool SceneManager::CreateGLTexture(const char* filename, std::string tag)
{
	int width = 0;
	int height = 0;
	int colorChannels = 0;
	GLuint textureID = 0;

	// indicate to always flip images vertically when loaded
	stbi_set_flip_vertically_on_load(true);

	// try to parse the image data from the specified image file
	unsigned char* image = stbi_load(
		filename,
		&width,
		&height,
		&colorChannels,
		0);

	// if the image was successfully read from the image file
	if (image)
	{
		std::cout << "Successfully loaded image:" << filename << ", width:" << width << ", height:" << height << ", channels:" << colorChannels << std::endl;

		glGenTextures(1, &textureID);
		glBindTexture(GL_TEXTURE_2D, textureID);

		// set the texture wrapping parameters
		glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_REPEAT);
		glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_REPEAT);
		// set texture filtering parameters
		// use the mipmaps when a texture is far away so it does not shimmer
		glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR_MIPMAP_LINEAR);
		glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);

		// if the loaded image is in RGB format
		if (colorChannels == 3)
			glTexImage2D(GL_TEXTURE_2D, 0, GL_RGB8, width, height, 0, GL_RGB, GL_UNSIGNED_BYTE, image);
		// if the loaded image is in RGBA format - it supports transparency
		else if (colorChannels == 4)
			glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA8, width, height, 0, GL_RGBA, GL_UNSIGNED_BYTE, image);
		else
		{
			std::cout << "Not implemented to handle image with " << colorChannels << " channels" << std::endl;
			return false;
		}

		// generate the texture mipmaps for mapping textures to lower resolutions
		glGenerateMipmap(GL_TEXTURE_2D);

		// free the image data from local memory
		stbi_image_free(image);
		glBindTexture(GL_TEXTURE_2D, 0); // Unbind the texture

		// register the loaded texture and associate it with the special tag string
		m_textureIDs[m_loadedTextures].ID = textureID;
		m_textureIDs[m_loadedTextures].tag = tag;
		m_loadedTextures++;

		return true;
	}

	std::cout << "Could not load image:" << filename << std::endl;

	// Error loading the image
	return false;
}

/***********************************************************
 *  BindGLTextures()
 *
 *  This method is used for binding the loaded textures to
 *  OpenGL texture memory slots.  There are up to 16 slots.
 ***********************************************************/
void SceneManager::BindGLTextures()
{
	for (int i = 0; i < m_loadedTextures; i++)
	{
		// bind textures on corresponding texture units
		glActiveTexture(GL_TEXTURE0 + i);
		glBindTexture(GL_TEXTURE_2D, m_textureIDs[i].ID);
	}
}

/***********************************************************
 *  DestroyGLTextures()
 *
 *  This method is used for freeing the memory in all the
 *  used texture memory slots.
 ***********************************************************/
void SceneManager::DestroyGLTextures()
{
	for (int i = 0; i < m_loadedTextures; i++)
	{
		glDeleteTextures(1, &m_textureIDs[i].ID);
	}
	m_loadedTextures = 0;
}

/***********************************************************
 *  FindTextureID()
 *
 *  This method is used for getting an ID for the previously
 *  loaded texture bitmap associated with the passed in tag.
 ***********************************************************/
int SceneManager::FindTextureID(std::string tag)
{
	int textureID = -1;
	int index = 0;
	bool bFound = false;

	while ((index < m_loadedTextures) && (bFound == false))
	{
		if (m_textureIDs[index].tag.compare(tag) == 0)
		{
			textureID = m_textureIDs[index].ID;
			bFound = true;
		}
		else
			index++;
	}

	return(textureID);
}

/***********************************************************
 *  FindTextureSlot()
 *
 *  This method is used for getting a slot index for the previously
 *  loaded texture bitmap associated with the passed in tag.
 ***********************************************************/
int SceneManager::FindTextureSlot(std::string tag)
{
	int textureSlot = -1;
	int index = 0;
	bool bFound = false;

	while ((index < m_loadedTextures) && (bFound == false))
	{
		if (m_textureIDs[index].tag.compare(tag) == 0)
		{
			textureSlot = index;
			bFound = true;
		}
		else
			index++;
	}

	return(textureSlot);
}

/***********************************************************
 *  FindMaterial()
 *
 *  This method is used for getting a material from the previously
 *  defined materials list that is associated with the passed in tag.
 ***********************************************************/
bool SceneManager::FindMaterial(std::string tag, OBJECT_MATERIAL& material)
{
	if (m_objectMaterials.size() == 0)
	{
		return(false);
	}

	int index = 0;
	bool bFound = false;
	while ((index < m_objectMaterials.size()) && (bFound == false))
	{
		if (m_objectMaterials[index].tag.compare(tag) == 0)
		{
			bFound = true;
			material.ambientColor = m_objectMaterials[index].ambientColor;
			material.ambientStrength = m_objectMaterials[index].ambientStrength;
			material.diffuseColor = m_objectMaterials[index].diffuseColor;
			material.specularColor = m_objectMaterials[index].specularColor;
			material.shininess = m_objectMaterials[index].shininess;
		}
		else
		{
			index++;
		}
	}

	// only report success when the tag was actually found
	return(bFound);
}

/***********************************************************
 *  SetTransformations()
 *
 *  This method is used for setting the transform buffer
 *  using the passed in transformation values.
 ***********************************************************/
void SceneManager::SetTransformations(
	glm::vec3 scaleXYZ,
	float XrotationDegrees,
	float YrotationDegrees,
	float ZrotationDegrees,
	glm::vec3 positionXYZ)
{
	// variables for this method
	glm::mat4 modelView;
	glm::mat4 scale;
	glm::mat4 rotationX;
	glm::mat4 rotationY;
	glm::mat4 rotationZ;
	glm::mat4 translation;

	// set the scale value in the transform buffer
	scale = glm::scale(scaleXYZ);
	// set the rotation values in the transform buffer
	rotationX = glm::rotate(glm::radians(XrotationDegrees), glm::vec3(1.0f, 0.0f, 0.0f));
	rotationY = glm::rotate(glm::radians(YrotationDegrees), glm::vec3(0.0f, 1.0f, 0.0f));
	rotationZ = glm::rotate(glm::radians(ZrotationDegrees), glm::vec3(0.0f, 0.0f, 1.0f));
	// set the translation value in the transform buffer
	translation = glm::translate(positionXYZ);

	modelView = translation * rotationX * rotationY * rotationZ * scale;

	if (NULL != m_pShaderManager)
	{
		m_pShaderManager->setMat4Value(g_ModelName, modelView);
	}
}

/***********************************************************
 *  SetShaderColor()
 *
 *  This method is used for setting the passed in color
 *  into the shader for the next draw command
 ***********************************************************/
void SceneManager::SetShaderColor(
	float redColorValue,
	float greenColorValue,
	float blueColorValue,
	float alphaValue)
{
	// variables for this method
	glm::vec4 currentColor;

	currentColor.r = redColorValue;
	currentColor.g = greenColorValue;
	currentColor.b = blueColorValue;
	currentColor.a = alphaValue;

	if (NULL != m_pShaderManager)
	{
		m_pShaderManager->setIntValue(g_UseTextureName, false);
		m_pShaderManager->setVec4Value(g_ColorValueName, currentColor);
	}
}

/***********************************************************
 *  SetShaderTexture()
 *
 *  This method is used for setting the texture data
 *  associated with the passed in ID into the shader.
 ***********************************************************/
void SceneManager::SetShaderTexture(
	std::string textureTag)
{
	if (NULL != m_pShaderManager)
	{
		m_pShaderManager->setIntValue(g_UseTextureName, true);

		int textureID = -1;
		textureID = FindTextureSlot(textureTag);
		m_pShaderManager->setSampler2DValue(g_TextureValueName, textureID);
	}
}

/***********************************************************
 *  SetTextureUVScale()
 *
 *  This method is used for setting the texture UV scale
 *  values into the shader.
 ***********************************************************/
void SceneManager::SetTextureUVScale(float u, float v)
{
	if (NULL != m_pShaderManager)
	{
		m_pShaderManager->setVec2Value("UVscale", glm::vec2(u, v));
	}
}

/***********************************************************
 *  SetShaderMaterial()
 *
 *  This method is used for passing the material values
 *  into the shader.
 ***********************************************************/
void SceneManager::SetShaderMaterial(
	std::string materialTag)
{
	if (m_objectMaterials.size() > 0)
	{
		OBJECT_MATERIAL material;
		bool bReturn = false;

		bReturn = FindMaterial(materialTag, material);
		if (bReturn == true)
		{
			m_pShaderManager->setVec3Value("material.ambientColor", material.ambientColor);
			m_pShaderManager->setFloatValue("material.ambientStrength", material.ambientStrength);
			m_pShaderManager->setVec3Value("material.diffuseColor", material.diffuseColor);
			m_pShaderManager->setVec3Value("material.specularColor", material.specularColor);
			m_pShaderManager->setFloatValue("material.shininess", material.shininess);
		}
	}
}

/**************************************************************/
/*** STUDENTS CAN MODIFY the code in the methods BELOW for  ***/
/*** preparing and rendering their own 3D replicated scenes.***/
/*** Please refer to the code in the OpenGL sample project  ***/
/*** for assistance.                                        ***/
/**************************************************************/

// object dimensions and placement for the desk scene; keeping them
// here means each object can be moved or resized in one place
namespace
{
	// coffee mug: center of the mug base on the desk
	const float MUG_RADIUS = 1.5f;  // radius of the mug body
	const float MUG_HEIGHT = 3.5f;  // height of the mug body
	const float MUG_X = 0.0f;
	const float MUG_Z = 0.0f;

	// book: lying flat to the left of the mug, turned slightly
	const float BOOK_WIDTH = 6.0f;      // left to right
	const float BOOK_THICKNESS = 1.0f;  // bottom to top
	const float BOOK_DEPTH = 8.0f;      // front to back
	const float BOOK_X = -6.5f;
	const float BOOK_Z = 0.5f;
	const float BOOK_ANGLE = 12.0f;     // degrees around Y

	// pencil: lying on the desk in front of the mug, angled across it
	const float PENCIL_RADIUS = 0.15f;
	const float PENCIL_BODY_LENGTH = 5.0f;
	const float PENCIL_TIP_LENGTH = 0.8f;
	const float PENCIL_ERASER_LENGTH = 0.5f;
	const float PENCIL_ANGLE = 20.0f;   // degrees around Y
	// center of the eraser end of the body, where the pencil starts
	const glm::vec3 PENCIL_START = glm::vec3(2.5f, 0.15f, 4.5f);

	// stress ball: resting behind and to the right of the mug
	const float BALL_RADIUS = 1.0f;
	const float BALL_X = 5.5f;
	const float BALL_Z = -1.5f;
}

/***********************************************************
 *  LoadSceneTextures()
 *
 *  This method is used for loading the image files used to
 *  texture the scene and binding them to texture slots.
 *  The image files are kept in the "textures" folder inside
 *  the project folder. All six images are 1024 x 1024 and were
 *  created for this project, so they are free to use.
 ***********************************************************/
void SceneManager::LoadSceneTextures()
{
	// no textures have been loaded yet, so start at the first slot
	m_loadedTextures = 0;

	// wood grain for the desktop; made to tile without seams
	CreateGLTexture("textures/desk_wood.jpg", "desk");

	// red glaze with a cream band and diamond for the mug body
	CreateGLTexture("textures/mug_body.jpg", "mugBody");

	// plain red glaze for the handle so it matches the body
	CreateGLTexture("textures/mug_glaze.jpg", "mugGlaze");

	// dark coffee with a lighter crema ring for the liquid surface
	CreateGLTexture("textures/coffee.jpg", "coffee");

	// dark blue cloth cover with a gold title panel for the book top
	CreateGLTexture("textures/book_cover.jpg", "bookCover");

	// cream page edges with fine lines for the book sides
	CreateGLTexture("textures/book_pages.jpg", "bookPages");

	// after the textures are loaded, bind them to texture slots;
	// there are 16 slots available for scene textures
	BindGLTextures();
}

/***********************************************************
 *  DefineObjectMaterials()
 *
 *  This method is used for defining the materials that tell
 *  the Phong shader how each surface reacts to light. In the
 *  course shader:
 *   - the material ambient term is added once for each of the
 *     4 light slots, so its strength is kept small
 *   - the diffuse color is added for every light that faces
 *     the surface, so it is kept moderate and neutral to let
 *     the texture colors show through
 *   - shininess multiplies the specular color, so it sets how
 *     bright the highlight is on each material
 ***********************************************************/
void SceneManager::DefineObjectMaterials()
{
	// values shared by every material: a soft neutral ambient and a
	// neutral diffuse response
	const glm::vec3 AMBIENT_COLOR = glm::vec3(1.0f, 1.0f, 1.0f);
	const float AMBIENT_STRENGTH = 0.03f;
	const glm::vec3 DIFFUSE_COLOR = glm::vec3(0.55f, 0.55f, 0.55f);

	OBJECT_MATERIAL material;
	material.ambientColor = AMBIENT_COLOR;
	material.ambientStrength = AMBIENT_STRENGTH;
	material.diffuseColor = DIFFUSE_COLOR;

	// varnished wood desk: a clear sheen where the lamp reflects
	material.tag = "wood";
	material.specularColor = glm::vec3(0.6f, 0.55f, 0.5f);
	material.shininess = 8.0f;
	m_objectMaterials.push_back(material);

	// glazed ceramic for the mug body and handle: bright highlights
	material.tag = "ceramic";
	material.specularColor = glm::vec3(0.8f, 0.8f, 0.8f);
	material.shininess = 12.0f;
	m_objectMaterials.push_back(material);

	// coffee surface: a liquid, so it reflects as brightly as the glaze
	material.tag = "coffee";
	material.specularColor = glm::vec3(0.8f, 0.8f, 0.8f);
	material.shininess = 12.0f;
	m_objectMaterials.push_back(material);

	// paper and cloth for the book: matte, almost no highlight
	material.tag = "paper";
	material.specularColor = glm::vec3(0.2f, 0.2f, 0.2f);
	material.shininess = 2.0f;
	m_objectMaterials.push_back(material);

	// painted wood for the pencil body: a light gloss
	material.tag = "paint";
	material.specularColor = glm::vec3(0.6f, 0.6f, 0.6f);
	material.shininess = 8.0f;
	m_objectMaterials.push_back(material);

	// rubber for the eraser and stress ball: a faint sheen
	material.tag = "rubber";
	material.specularColor = glm::vec3(0.4f, 0.4f, 0.4f);
	material.shininess = 4.0f;
	m_objectMaterials.push_back(material);
}

/***********************************************************
 *  SetupSceneLights()
 *
 *  This method is used for adding the light sources to the
 *  scene. Two point lights are used:
 *   - a warm desk lamp high up and behind the book, which is
 *     the main light and puts a highlight on the desk
 *   - a cool blue room light low in front and to the right,
 *     which lights the fronts and sides of the objects while
 *     only grazing the desk, so it fills shadows without
 *     washing out the lamp
 *  The course shader colors each light through its ambient
 *  term, so the lamp's ambient color is warm and the room
 *  light's is blue. Together the ambient terms keep every
 *  part of the scene out of complete shadow.
 ***********************************************************/
void SceneManager::SetupSceneLights()
{
	// tell the shader to use the custom Phong lighting
	m_pShaderManager->setIntValue(g_UseLightingName, true);

	// light 0: warm orange desk lamp (key light)
	m_pShaderManager->setVec3Value("lightSources[0].position", glm::vec3(-4.0f, 8.0f, -3.0f));
	m_pShaderManager->setVec3Value("lightSources[0].ambientColor", glm::vec3(0.12f, 0.07f, 0.02f));
	m_pShaderManager->setVec3Value("lightSources[0].diffuseColor", glm::vec3(1.0f, 0.85f, 0.6f));
	m_pShaderManager->setVec3Value("lightSources[0].specularColor", glm::vec3(1.0f, 0.9f, 0.75f));
	// a higher focal strength gives a smaller, sharper highlight
	m_pShaderManager->setFloatValue("lightSources[0].focalStrength", 32.0f);
	m_pShaderManager->setFloatValue("lightSources[0].specularIntensity", 0.05f);

	// light 1: cool blue room light (fill light), kept low so its
	// light hits the desk at a shallow angle
	m_pShaderManager->setVec3Value("lightSources[1].position", glm::vec3(8.0f, 2.5f, 10.0f));
	m_pShaderManager->setVec3Value("lightSources[1].ambientColor", glm::vec3(0.02f, 0.05f, 0.12f));
	m_pShaderManager->setVec3Value("lightSources[1].diffuseColor", glm::vec3(0.6f, 0.7f, 1.0f));
	m_pShaderManager->setVec3Value("lightSources[1].specularColor", glm::vec3(0.6f, 0.7f, 1.0f));
	m_pShaderManager->setFloatValue("lightSources[1].focalStrength", 16.0f);
	m_pShaderManager->setFloatValue("lightSources[1].specularIntensity", 0.01f);

	// lights 2 and 3 are not used, but the shader still loops over
	// them and adds diffuse light for any light facing a surface.
	// Placing them far below the desk means they only face the
	// undersides of objects, which are never seen, and zero colors
	// and intensity remove their ambient and specular parts. The
	// focal strength must not be 0, because pow(0, 0) is undefined
	// on the GPU and can turn pixels black
	for (int i = 2; i < 4; i++)
	{
		std::string light = "lightSources[" + std::to_string(i) + "].";
		m_pShaderManager->setVec3Value((light + "position").c_str(), glm::vec3(0.0f, -1000.0f, 0.0f));
		m_pShaderManager->setVec3Value((light + "ambientColor").c_str(), glm::vec3(0.0f));
		m_pShaderManager->setVec3Value((light + "diffuseColor").c_str(), glm::vec3(0.0f));
		m_pShaderManager->setVec3Value((light + "specularColor").c_str(), glm::vec3(0.0f));
		m_pShaderManager->setFloatValue((light + "focalStrength").c_str(), 1.0f);
		m_pShaderManager->setFloatValue((light + "specularIntensity").c_str(), 0.0f);
	}
}

/***********************************************************
 *  PrepareScene()
 *
 *  This method is used for preparing the 3D scene by loading
 *  the shapes, textures in memory to support the 3D scene
 *  rendering
 ***********************************************************/
void SceneManager::PrepareScene()
{
	// load the texture image files for the scene objects
	LoadSceneTextures();

	// define the surface materials and add the scene lights
	DefineObjectMaterials();
	SetupSceneLights();

	// only one instance of a particular mesh needs to be
	// loaded in memory no matter how many times it is drawn
	// in the rendered 3D scene

	m_basicMeshes->LoadPlaneMesh();    // desk surface and book cover
	m_basicMeshes->LoadCylinderMesh(); // mug body, coffee, pencil body and eraser
	m_basicMeshes->LoadTorusMesh();    // mug handle
	m_basicMeshes->LoadBoxMesh();      // book
	m_basicMeshes->LoadConeMesh();     // pencil tip
	m_basicMeshes->LoadSphereMesh();   // stress ball
}

/***********************************************************
 *  RenderScene()
 *
 *  This method is used for rendering the 3D scene by
 *  transforming and drawing the basic 3D shapes. Each
 *  object in the scene is drawn by its own method so new
 *  objects can be added without crowding this one.
 ***********************************************************/
void SceneManager::RenderScene()
{
	RenderDesk();
	RenderMug();
	RenderBook();
	RenderPencil();
	RenderStressBall();
}

/***********************************************************
 *  RenderDesk()
 *
 *  This method is used for drawing the desk plane that every
 *  object in the scene rests on.
 *
 *  Mesh origin used for positioning (from ShapeMeshes):
 *   - plane: centered on origin, spans -1 to 1 in X and Z
 ***********************************************************/
void SceneManager::RenderDesk()
{
	// declare the variables for the transformations
	glm::vec3 scaleXYZ;
	float XrotationDegrees = 0.0f;
	float YrotationDegrees = 0.0f;
	float ZrotationDegrees = 0.0f;
	glm::vec3 positionXYZ;

	/****************************************************************/
	/*** DESK PLANE                                                ***/
	/****************************************************************/
	// wide, flat plane that every object sits on
	scaleXYZ = glm::vec3(20.0f, 1.0f, 10.0f);

	// no rotation needed, the plane mesh is already horizontal
	XrotationDegrees = 0.0f;
	YrotationDegrees = 0.0f;
	ZrotationDegrees = 0.0f;

	// centered at the world origin
	positionXYZ = glm::vec3(0.0f, 0.0f, 0.0f);

	SetTransformations(
		scaleXYZ,
		XrotationDegrees,
		YrotationDegrees,
		ZrotationDegrees,
		positionXYZ);

	// tile the wood texture 4 times across and 2 times deep; the
	// desk is 20 x 10 units, so each tile covers a 5 x 5 square and
	// the grain keeps its shape instead of stretching across the desk
	SetShaderTexture("desk");
	SetTextureUVScale(4.0f, 2.0f);

	// varnished wood reflects the lamp light off the desk plane
	SetShaderMaterial("wood");

	m_basicMeshes->DrawPlaneMesh();
	/****************************************************************/
}

/***********************************************************
 *  RenderMug()
 *
 *  This method is used for drawing the coffee mug from three
 *  basic shapes: a cylinder body, a thin cylinder for the
 *  coffee surface, and a torus handle. Each part has its own
 *  texture so the parts read as one ceramic mug.
 *
 *  Mesh origins used for positioning (from ShapeMeshes):
 *   - cylinder: base sits at y = 0, top at y = 1, radius 1
 *   - torus:    centered on origin, ring stands in the XY plane
 *  Because of this, the coffee and handle are translated up
 *  from the desk by a fraction of the mug height.
 ***********************************************************/
void SceneManager::RenderMug()
{
	// declare the variables for the transformations
	glm::vec3 scaleXYZ;
	float XrotationDegrees = 0.0f;
	float YrotationDegrees = 0.0f;
	float ZrotationDegrees = 0.0f;
	glm::vec3 positionXYZ;

	/****************************************************************/
	/*** MUG BODY (upright cylinder)                               ***/
	/****************************************************************/
	// radius scales X and Z, height scales Y
	scaleXYZ = glm::vec3(MUG_RADIUS, MUG_HEIGHT, MUG_RADIUS);

	// no rotation needed, the cylinder mesh already stands upright
	XrotationDegrees = 0.0f;
	YrotationDegrees = 0.0f;
	ZrotationDegrees = 0.0f;

	// cylinder base is at its origin, so y = 0 puts it on the desk
	positionXYZ = glm::vec3(MUG_X, 0.0f, MUG_Z);

	SetTransformations(
		scaleXYZ,
		XrotationDegrees,
		YrotationDegrees,
		ZrotationDegrees,
		positionXYZ);

	// tile the body texture 3 times around the mug so the diamond
	// in the cream band repeats on every side, and once from bottom
	// to top so the band stays near the rim
	SetShaderTexture("mugBody");
	SetTextureUVScale(3.0f, 1.0f);
	SetShaderMaterial("ceramic");

	m_basicMeshes->DrawCylinderMesh(false, true, true); // skip the top so the mug is open;

	/****************************************************************/
	/*** COFFEE (thin cylinder inside the mug)                     ***/
	/****************************************************************/
	// slightly narrower than the body so it sits inside the walls,
	// and only a sliver tall so it reads as a liquid surface
	scaleXYZ = glm::vec3(MUG_RADIUS * 0.95f, 0.02f, MUG_RADIUS * 0.95f);

	// no rotation needed, the surface stays level
	XrotationDegrees = 0.0f;
	YrotationDegrees = 0.0f;
	ZrotationDegrees = 0.0f;

	// raised to 85 percent of the mug height, just below the rim
	positionXYZ = glm::vec3(MUG_X, MUG_HEIGHT * 0.85f, MUG_Z);

	SetTransformations(
		scaleXYZ,
		XrotationDegrees,
		YrotationDegrees,
		ZrotationDegrees,
		positionXYZ);

	// one copy of the coffee texture so the crema ring is centered
	// on the top of the cylinder
	SetShaderTexture("coffee");
	SetTextureUVScale(1.0f, 1.0f);
	SetShaderMaterial("coffee");

	m_basicMeshes->DrawCylinderMesh();

	/****************************************************************/
	/*** MUG HANDLE (torus)                                        ***/
	/****************************************************************/
	// slightly narrower than tall so the handle looks like a loop
	scaleXYZ = glm::vec3(0.9f, 1.0f, 1.0f);

	// turn -20 degrees on Y so the handle angles toward the camera
	XrotationDegrees = 0.0f;
	YrotationDegrees = -20.0f;
	ZrotationDegrees = 0.0f;

	// ring center sits on the mug wall at mid height; 1.41 and 0.51
	// are the mug radius (1.5) at 20 degrees around the mug, so the
	// inner half of the ring is hidden inside the body
	positionXYZ = glm::vec3(MUG_X + 1.41f, MUG_HEIGHT * 0.5f, MUG_Z + 0.51f);

	SetTransformations(
		scaleXYZ,
		XrotationDegrees,
		YrotationDegrees,
		ZrotationDegrees,
		positionXYZ);

	// plain glaze matches the body color without repeating the
	// band, which would look broken on the thin handle
	SetShaderTexture("mugGlaze");
	SetTextureUVScale(1.0f, 1.0f);
	SetShaderMaterial("ceramic");

	m_basicMeshes->DrawTorusMesh();
	/****************************************************************/
}

/***********************************************************
 *  RenderBook()
 *
 *  This method is used for drawing the closed book from a
 *  box for the pages and a plane laid on top for the cover,
 *  so the top and sides can use different textures.
 *
 *  Mesh origins used for positioning (from ShapeMeshes):
 *   - box:   centered on origin, 1 unit on each side
 *   - plane: centered on origin, spans -1 to 1 in X and Z
 ***********************************************************/
void SceneManager::RenderBook()
{
	glm::vec3 scaleXYZ;
	glm::vec3 positionXYZ;

	/****************************************************************/
	/*** BOOK PAGES (box)                                          ***/
	/****************************************************************/
	// the box is centered on its origin, so lift it by half its
	// thickness to rest it on the desk
	scaleXYZ = glm::vec3(BOOK_WIDTH, BOOK_THICKNESS, BOOK_DEPTH);
	positionXYZ = glm::vec3(BOOK_X, BOOK_THICKNESS * 0.5f, BOOK_Z);

	SetTransformations(scaleXYZ, 0.0f, BOOK_ANGLE, 0.0f, positionXYZ);

	// the page lines run along the long side of each face
	SetShaderTexture("bookPages");
	SetTextureUVScale(1.0f, 1.0f);
	SetShaderMaterial("paper");

	m_basicMeshes->DrawBoxMesh();

	/****************************************************************/
	/*** BOOK COVER (plane on top of the box)                      ***/
	/****************************************************************/
	// the plane spans 2 units, so half the book size fills the top;
	// it sits a hair above the box so the two surfaces do not flicker
	scaleXYZ = glm::vec3(BOOK_WIDTH * 0.5f, 1.0f, BOOK_DEPTH * 0.5f);
	positionXYZ = glm::vec3(BOOK_X, BOOK_THICKNESS + 0.01f, BOOK_Z);

	SetTransformations(scaleXYZ, 0.0f, BOOK_ANGLE, 0.0f, positionXYZ);

	// one copy of the cover so the title panel stays centered
	SetShaderTexture("bookCover");
	SetTextureUVScale(1.0f, 1.0f);
	SetShaderMaterial("paper");

	m_basicMeshes->DrawPlaneMesh();
	/****************************************************************/
}

/***********************************************************
 *  RenderPencil()
 *
 *  This method is used for drawing the pencil from three
 *  shapes laid end to end: a short cylinder for the eraser,
 *  a long cylinder for the body, and a cone for the tip.
 *
 *  The cylinder and cone meshes stand along +Y, so each part
 *  is turned -90 degrees on Z to lie along +X, then turned
 *  on Y to angle the pencil across the desk. Each part is
 *  placed at its distance along that direction from
 *  PENCIL_START, so the three parts stay joined at any angle.
 ***********************************************************/
void SceneManager::RenderPencil()
{
	glm::vec3 scaleXYZ;
	glm::vec3 positionXYZ;

	// direction the pencil points, from the eraser toward the tip;
	// turning +X by the pencil angle around Y gives (cos, 0, -sin)
	float angleRadians = glm::radians(PENCIL_ANGLE);
	glm::vec3 direction = glm::vec3(cos(angleRadians), 0.0f, -sin(angleRadians));

	/****************************************************************/
	/*** ERASER (short cylinder behind the body)                   ***/
	/****************************************************************/
	scaleXYZ = glm::vec3(PENCIL_RADIUS, PENCIL_ERASER_LENGTH, PENCIL_RADIUS);
	positionXYZ = PENCIL_START - direction * PENCIL_ERASER_LENGTH;

	SetTransformations(scaleXYZ, 0.0f, PENCIL_ANGLE, -90.0f, positionXYZ);

	// solid colors are enough for the small pencil parts; the
	// lighting still shades them
	SetShaderColor(0.95f, 0.55f, 0.6f, 1.0f);  // pink
	SetShaderMaterial("rubber");

	m_basicMeshes->DrawCylinderMesh();

	/****************************************************************/
	/*** BODY (long cylinder)                                      ***/
	/****************************************************************/
	scaleXYZ = glm::vec3(PENCIL_RADIUS, PENCIL_BODY_LENGTH, PENCIL_RADIUS);
	positionXYZ = PENCIL_START;

	SetTransformations(scaleXYZ, 0.0f, PENCIL_ANGLE, -90.0f, positionXYZ);

	SetShaderColor(0.95f, 0.75f, 0.1f, 1.0f);  // school-bus yellow
	SetShaderMaterial("paint");

	m_basicMeshes->DrawCylinderMesh();

	/****************************************************************/
	/*** TIP (cone at the front of the body)                       ***/
	/****************************************************************/
	scaleXYZ = glm::vec3(PENCIL_RADIUS, PENCIL_TIP_LENGTH, PENCIL_RADIUS);
	positionXYZ = PENCIL_START + direction * PENCIL_BODY_LENGTH;

	SetTransformations(scaleXYZ, 0.0f, PENCIL_ANGLE, -90.0f, positionXYZ);

	SetShaderColor(0.85f, 0.7f, 0.5f, 1.0f);   // bare sharpened wood
	SetShaderMaterial("paint");

	m_basicMeshes->DrawConeMesh();
	/****************************************************************/
}

/***********************************************************
 *  RenderStressBall()
 *
 *  This method is used for drawing the stress ball as a
 *  single sphere resting on the desk.
 *
 *  Mesh origin used for positioning (from ShapeMeshes):
 *   - sphere: centered on origin, radius 1
 ***********************************************************/
void SceneManager::RenderStressBall()
{
	// the sphere is centered on its origin, so lift it by its
	// radius to rest it on the desk
	glm::vec3 scaleXYZ = glm::vec3(BALL_RADIUS, BALL_RADIUS, BALL_RADIUS);
	glm::vec3 positionXYZ = glm::vec3(BALL_X, BALL_RADIUS, BALL_Z);

	SetTransformations(scaleXYZ, 0.0f, 0.0f, 0.0f, positionXYZ);

	SetShaderColor(0.15f, 0.45f, 0.85f, 1.0f);  // bright blue
	SetShaderMaterial("rubber");

	m_basicMeshes->DrawSphereMesh();
}
