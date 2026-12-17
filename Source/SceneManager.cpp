///////////////////////////////////////////////////////////////////////////////
// shadermanager.cpp
// ============
// manage the loading and rendering of 3D scenes
//
//  AUTHOR: Brian Battersby - SNHU Instructor / Computer Science
//	Created for CS-330-Computational Graphics and Visualization, Nov. 1st, 2023
///////////////////////////////////////////////////////////////////////////////

#include "SceneManager.h"
#include <string>
#include "ShapeMeshes.h"

#ifndef STB_IMAGE_IMPLEMENTATIO
#define STB_IMAGE_IMPLEMENTATION
#include "stb_image.h"
#endif

#include <glm/gtx/transform.hpp>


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
SceneManager::SceneManager(ShaderManager *pShaderManager)
{
	m_pShaderManager = pShaderManager;
	m_basicMeshes = new ShapeMeshes();
	m_loadedTextures = 0;
}

/***********************************************************
 *  ~SceneManager()
 *
 *  The destructor for the class
 ***********************************************************/
SceneManager::~SceneManager()
{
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
		glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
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
		glGenTextures(1, &m_textureIDs[i].ID);
	}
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

	return(true);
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
/*** for assistance.    Samantha Beaulieu                   ***/
/**************************************************************/


/***********************************************************
 *  PrepareScene()
 *
 *  This method is used for preparing the 3D scene by loading
 *  the shapes, textures in memory to support the 3D scene 
 *  rendering
 ***********************************************************/
void SceneManager::PrepareScene()
{
	// Load reusable 3D shapes for the ground, canopy roof, and support posts
	m_basicMeshes->LoadPlaneMesh();
	m_basicMeshes->LoadTaperedCylinderMesh();
	m_basicMeshes->LoadCylinderMesh();
	m_basicMeshes->LoadTorusMesh();
	m_basicMeshes->LoadBoxMesh();
	m_basicMeshes->DrawSphereMesh();

	// Create a material preset for lit playground surfaces
	OBJECT_MATERIAL sunLitMat;
	// Name tag used to look up this material in SetShaderMaterial
	sunLitMat.tag = "playgroundMat";
	// Base ambient color for the material
	sunLitMat.ambientColor = glm::vec3(0.25f, 0.25f, 0.25f);
	// How strongly ambient light affects this material
	sunLitMat.ambientStrength = 0.25f;
	// Main surface color response to direct light
	sunLitMat.diffuseColor = glm::vec3(0.85f, 0.85f, 0.85f);
	// Color of shiny highlights on the surface
	sunLitMat.specularColor = glm::vec3(0.50f, 0.50f, 0.50f);
	// Shininess factor for surface highlights
	sunLitMat.shininess = 32.0f;
	// Save the material so it can be applied during rendering
	m_objectMaterials.push_back(sunLitMat);

	// Set up the sun lighting values
	SetupSceneLights();
	// Load and bind the textures used by the scene
	LoadSceneTextures();
}
	/**********************************************************
	 *              LoadSceneTextures()
	 *
	 *  This method is used for loading the textures into memory
	 *  for use in the 3D scene rendering.
	 ***********************************************************/
	void SceneManager::LoadSceneTextures()
	{
		bool bIsLoaded = false;

		//  Shingle texture for the tapered canopy roof
		bIsLoaded = CreateGLTexture(
			"Utilities/textures/green.jpg", //location of the texture file
			"green"); //tag for the texture to be used in the shader

		if (!bIsLoaded)
		{
			std::cout << "Could not load green texture." << std::endl;
		}

		// Cream texture for the four canopy posts
		bIsLoaded = CreateGLTexture(
			"Utilities/textures/metal.jpg", //location of the texture file
			"metal"); //tag for the texture to be used in the shader
		if (!bIsLoaded)
		{
			std::cout << "Could not load metal texture." << std::endl;
		}
		//  texture for tire 
		bIsLoaded = CreateGLTexture(
			"Utilities/textures/tire.jpg", //location of the texture file
			"tire"); //tag for the texture to be used in the shader
		if (!bIsLoaded)
		{
			std::cout << "Could not load tire texture." << std::endl;
		}
		// texture for the climbing wall 
		bIsLoaded = CreateGLTexture(
			"Utilities/textures/climbingwall.jpg", //location of the texture file
			"climbingwall"); //tag for the texture to be used in the shader
		if (!bIsLoaded)
		{
			std::cout << "Could not load climbing wall texture." << std::endl;
		}
		// texture for the slide
		bIsLoaded = CreateGLTexture(
			"Utilities/textures/yellow.jpg", //location of the texture file
			"yellow"); //tag for the texture to be used in the shader
		if (!bIsLoaded)
		{
			std::cout << "Could not load yellow texture." << std::endl;
		}


		// Bind all loaded textures to texture units
		BindGLTextures();
	}


/***********************************************************
 *  RenderScene()
 *
 *  This method is used for rendering the 3D scene by 
 *  transforming and drawing the basic 3D shapes
 ***********************************************************/


	void SceneManager::SetupSceneLights()
	{
		// Sun position high up and to the right (+X, +Y) matching the circled area
		const glm::vec3 sunPos(10.0f, 9.5f, -5.0f);
		const glm::vec3 playgroundCenter(-3.0f, 3.0f, 0.0f);

		// Direction sunlight travels FROM the sun TOWARD the playground
		m_sunLight.direction = glm::normalize(playgroundCenter - sunPos);

		// Cool sky-tinted ambient fill + warm sunlight diffuse/specular
		m_sunLight.ambient = glm::vec3(0.20f, 0.24f, 0.30f);
		m_sunLight.diffuse = glm::vec3(1.00f, 0.95f, 0.85f);
		m_sunLight.specular = glm::vec3(0.80f, 0.78f, 0.70f);
	}
	void SceneManager::RenderScene()
	{
		// Set sky background color and clear buffers
		glClearColor(0.45f, 0.72f, 0.98f, 1.0f);
		glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
		glCullFace(GL_BACK);

		// Push m_sunLight values using m_pShaderManager's vec3 uniform method
		// (Check ShaderManager.h for the exact method name, e.g. setVec3Value / SetVec3Value)
		if (m_pShaderManager != nullptr)
		{
			m_pShaderManager->setIntValue(g_UseLightingName, true);
			SetShaderMaterial("playgroundMat");

			// Set camera/view position so specular highlights calculate properly
			m_pShaderManager->setVec3Value("viewPosition", glm::vec3(0.0f, 6.0f, 18.0f));

			// Sun position high and to the right (+X)
			m_pShaderManager->setVec3Value("lightSources[0].position", glm::vec3(7.0f, 15.0f, 7.0f));
			// Soft cool ambient fill light
			m_pShaderManager->setVec3Value("lightSources[0].ambientColor", glm::vec3(0.08f, 0.09f, 0.11f));
			// Warm sunlight color
			m_pShaderManager->setVec3Value("lightSources[0].diffuseColor", glm::vec3(1.00f, 0.95f, 0.85f));
			// Specular highlight color
			m_pShaderManager->setVec3Value("lightSources[0].specularColor", glm::vec3(0.80f, 0.78f, 0.70f));
			// Controls highlight size/sharpness
			m_pShaderManager->setFloatValue("lightSources[0].focalStrength", 32.0f);
			// Controls highlight brightness
			m_pShaderManager->setFloatValue("lightSources[0].specularIntensity", 0.5f);

			// Clear unused light slots (1 through 3) so they don't add extra light
			for (int i = 1; i < 4; ++i)
			{
				// Build the shader uniform name prefix for the current light slot
				std::string prefix = "lightSources[" + std::to_string(i) + "]";

				// Turn off position and color values for this unused light
				m_pShaderManager->setVec3Value((prefix + ".position").c_str(), glm::vec3(0.0f));
				m_pShaderManager->setVec3Value((prefix + ".ambientColor").c_str(), glm::vec3(0.0f));
				m_pShaderManager->setVec3Value((prefix + ".diffuseColor").c_str(), glm::vec3(0.0f));
				m_pShaderManager->setVec3Value((prefix + ".specularColor").c_str(), glm::vec3(0.0f));

				// Reset specular settings so no highlight is added
				m_pShaderManager->setFloatValue((prefix + ".focalStrength").c_str(), 1.0f);
				m_pShaderManager->setFloatValue((prefix + ".specularIntensity").c_str(), 0.0f);

			}
		}

		// declare the variables for the transformations
		glm::vec3 scaleXYZ;
		float XrotationDegrees = 0.0f;
		float YrotationDegrees = 0.0f;
		float ZrotationDegrees = 0.0f;
		glm::vec3 positionXYZ;

		/*** Set needed transformations before drawing the basic mesh.  ***/
		/*** This same ordering of code should be used for transforming ***/
		/*** and drawing all the basic 3D shapes.						***/
		/******************************************************************/

		// 1.Ground plane: greenish turf/ground base
		scaleXYZ = glm::vec3(24.0f, 1.0f, 14.0f);

		XrotationDegrees = 0.0f;
		YrotationDegrees = 0.0f;
		ZrotationDegrees = 0.0f;

		positionXYZ = glm::vec3(0.0f, 0.0f, 0.0f);

		SetTransformations(
			scaleXYZ,
			XrotationDegrees,
			YrotationDegrees,
			ZrotationDegrees,
			positionXYZ);

		// 2.Earthy/grass green color for the ground plane
		SetShaderColor(0.25f, 0.55f, 0.25f, 1.0f);

		m_basicMeshes->DrawPlaneMesh();



		////////////////////////////////////////////
		//////////Playground canopy/////////////////
	   //////////////////////////////////////////////

		const glm::vec3 canopyScale(1.5f, 1.5f, 1.5f);
		const glm::vec3 canopyPos(-4.0f, 7.0f, 0.0f);

		XrotationDegrees = 0.0f;
		YrotationDegrees = 0.0f;
		ZrotationDegrees = 0.0f;

		// Outer tapered canopy roof
		scaleXYZ = canopyScale;
		positionXYZ = canopyPos;
		SetTransformations(
			scaleXYZ,
			XrotationDegrees,
			YrotationDegrees,
			ZrotationDegrees,
			positionXYZ);

		SetShaderTexture("green");
		SetTextureUVScale(0.5f, 0.5f);
		m_basicMeshes->DrawTaperedCylinderMesh();


		/////////////////////////////////////////////////////////////
		/////////////////Elevated Railings & Ground Legs/////////////
		/////////////////////////////////////////////////////////////

		const float deckY = 4.4f;
		const float topRailY = 5.0f;
		const float legHeight = deckY;
		const float legCenterY = legHeight * 0.5f;
		const float railZ[2] = { -0.5f, 0.5f };

		const float roofBottomY = 6.2f;
		const float canopyExtHeight = roofBottomY - deckY;
		const float canopyExtCenterY = deckY + canopyExtHeight * 0.5f;

		const float balusterHeight = topRailY - deckY;
		const float balusterCenterY = deckY + balusterHeight * 0.5f;

		// Aligned left end post on both front/back sides (railZ[s])
		const float leftEndX = -5.1f;
		const float endPostHeight = topRailY + 0.50f;
		const float endPostCenterY = endPostHeight * 0.5f;

		// Shortened rail spans (avoids floating overhang on the right and leaves slide gap on back)
		const float railMinX = -3.15f;
		const float railMaxX = -0.80f;
		const float gapStartX = -1.85f;
		const float gapEndX = -0.95f;
		const float railYs[2] = { deckY + 0.50f, topRailY + 0.50f };

		SetTextureUVScale(1.0f, 1.0f);

		for (int s = 0; s < 2; ++s)
		{
			const float railMinX = -4.50f;
			const float railMaxX = -1.50f;
			const float backEndX = -1.50f;
			const float railYs[2] = { deckY + 0.50f, topRailY + 0.50f };

			XrotationDegrees = 0.0f;
			YrotationDegrees = 0.0f;
			ZrotationDegrees = 90.0f;
			SetShaderTexture("metal");

			for (int rIdx = 0; rIdx < 2; ++rIdx)
			{
				float ry = railYs[rIdx];

				if (s == 0) // Back rail
				{
					float backLen = backEndX - railMinX;
					if (backLen > 0.0f)
					{
						scaleXYZ = glm::vec3(0.06f, backLen, 0.06f);
						positionXYZ = glm::vec3(railMinX + 2.0f, ry, railZ[s]);
						SetTransformations(scaleXYZ, XrotationDegrees, YrotationDegrees, ZrotationDegrees, positionXYZ);
						m_basicMeshes->DrawCylinderMesh();
					}
				}
				else // Front rail
				{
					float frontLen = railMaxX - railMinX;
					if (frontLen > 0.0f)
					{
						scaleXYZ = glm::vec3(0.06f, frontLen, 0.06f);
						positionXYZ = glm::vec3(railMinX + 2.0f, ry, railZ[s]);
						SetTransformations(scaleXYZ, XrotationDegrees, YrotationDegrees, ZrotationDegrees, positionXYZ);
						m_basicMeshes->DrawCylinderMesh();
					}
				}
			}

			// Vertical support legs from ground (y = 0.0f) up to deckY
			const float supportX[4] = { -5.6f, -4.5f, -3.5f, -0.8f };
			for (int p = 0; p < 4; ++p)
			{
				scaleXYZ = glm::vec3(0.09f, legHeight, 0.09f);
				XrotationDegrees = 0.0f;
				YrotationDegrees = 0.0f;
				ZrotationDegrees = 0.0f;
				positionXYZ = glm::vec3(supportX[p], legCenterY - 1.0f, railZ[s]);
				SetTransformations(scaleXYZ, XrotationDegrees, YrotationDegrees, ZrotationDegrees, positionXYZ);
				SetShaderTexture("metal");
				m_basicMeshes->DrawCylinderMesh();
			}

			// Canopy posts extending the two center legs (x = -4.5f, -3.5f) up to roofBottomY
			const float canopyX[2] = { -4.5f, -3.5f };
			for (int c = 0; c < 2; ++c)
			{
				scaleXYZ = glm::vec3(0.11f, canopyExtHeight, 0.11f);
				XrotationDegrees = 0.0f;
				YrotationDegrees = 0.0f;
				ZrotationDegrees = 0.0f;
				positionXYZ = glm::vec3(canopyX[c], canopyExtCenterY, railZ[s]);
				SetTransformations(scaleXYZ, XrotationDegrees, YrotationDegrees, ZrotationDegrees, positionXYZ);
				SetShaderTexture("metal");
				SetTextureUVScale(1.0f, 3.0f);
				m_basicMeshes->DrawCylinderMesh();
				SetTextureUVScale(0.5f, 0.5f);
			}

			// Short vertical balusters between deckY and topRailY
			for (int b = 0; b < 10; ++b)
			{
				float bx = -5.4f + b * 0.628f;
				float maxAllowedX = (s == 0) ? backEndX : railMaxX;
				if (bx < railMinX || bx > maxAllowedX)
				{
					continue;
				}
				scaleXYZ = glm::vec3(0.035f, balusterHeight, 0.035f);
				XrotationDegrees = 0.0f;
				YrotationDegrees = 0.0f;
				ZrotationDegrees = 0.0f;
				positionXYZ = glm::vec3(bx - 1.0f, balusterCenterY + 0.25f, railZ[s]);
				SetTransformations(scaleXYZ, XrotationDegrees, YrotationDegrees, ZrotationDegrees, positionXYZ);
				SetShaderTexture("metal");
				m_basicMeshes->DrawCylinderMesh();
			}

			// Platform / walkway between the front and back railings (railZ[0] to railZ[1])
			const float platformLength = 4.8f;
			const float platformCenterX = -0.75f;
			const float platformThickness = 0.10f;
			const float platformWidthZ = railZ[1] - railZ[0];
			const float platformCenterZ = 0.5f * (railZ[0] + railZ[1]);
			const float platformTopY = deckY + 0.45f;
			const float platformCenterY = platformTopY - (platformThickness * 0.5f);

			scaleXYZ = glm::vec3(platformLength, platformThickness, platformWidthZ);
			XrotationDegrees = 0.0f;
			YrotationDegrees = 0.0f;
			ZrotationDegrees = 0.0f;
			positionXYZ = glm::vec3(platformCenterX - 2.40f, platformCenterY, platformCenterZ);

			SetTransformations(scaleXYZ, XrotationDegrees, YrotationDegrees, ZrotationDegrees, positionXYZ);
			SetShaderTexture("metal");
			SetTextureUVScale(0.5f, 0.5f);
			m_basicMeshes->DrawBoxMesh();
			SetTextureUVScale(0.5f, 0.5f);
		}

		// Three horizontal bars at the right end of the rail section (between railZ[0] and railZ[1])
		const float endRailX = 1.65f;
		const float zSpan = railZ[1] - railZ[0];
		const float zMid = 0.5f * (railZ[0] + railZ[1]);
		const float lowerRailY = deckY + 0.50f;
		const float upperRailY = topRailY + 0.50f;
		const float midRailY = 0.5f * (lowerRailY + upperRailY);
		const float endBarHeights[3] = { upperRailY, midRailY, lowerRailY };

		scaleXYZ = glm::vec3(0.06f, zSpan, 0.06f);
		XrotationDegrees = 90.0f;
		YrotationDegrees = 0.0f;
		ZrotationDegrees = 0.0f;
		SetShaderTexture("metal");

		for (int i = 0; i < 3; ++i)
		{
			positionXYZ = glm::vec3(endRailX - 2.50f, endBarHeights[i], zMid - 0.50f);
			SetTransformations(scaleXYZ, XrotationDegrees, YrotationDegrees, ZrotationDegrees, positionXYZ);
			m_basicMeshes->DrawCylinderMesh();
		}

		// Stacked horizontal bars on the left side starting at topRailY + 0.50f
		const float swingBarX = -5.05f - 0.48f;
		const float swingBarZ = 0.5f * (railZ[0] + railZ[1]) - 0.46f;
		const float swingBarLength = railZ[1] - railZ[0];

		const float baseSwingY = topRailY + 0.50f;
		const float barStepY = 0.60f;

		scaleXYZ = glm::vec3(0.06f, swingBarLength, 0.06f);
		XrotationDegrees = 90.0f;
		YrotationDegrees = 0.0f;
		ZrotationDegrees = 0.0f;
		SetShaderTexture("metal");

		for (int i = 0; i < 2; ++i)
		{
			const float barY = baseSwingY + i * barStepY;
			positionXYZ = glm::vec3(swingBarX - 0.03f, barY - 0.54f, swingBarZ);
			SetTransformations(scaleXYZ, XrotationDegrees, YrotationDegrees, ZrotationDegrees, positionXYZ);
			m_basicMeshes->DrawCylinderMesh();
		}
		/////////////////////////////////////////////////////
		////////////////////Tire Swing///////////////////////
		////////////////////////////////////////////////////
		float swingX = -6.8f;
		float swingZ = 0.0f;

		// Independent controls (tweak any one without moving the others)
		float armY = 4.2f;
		float armStartX = -5.6f;

		float swivelY = 4.2f;
		float swivelLen = 0.16f;

		float ropeCenterY = 3.25f;
		float ropeLen = 1.50f; // Shortened from 2.50f

		float tireY = 1.90f;   // Raised from 1.30f for ground clearance as it sways

		// 1. Horizontal support rod
		const float armLen = (armStartX > swingX) ? (armStartX - swingX) : (swingX - armStartX);
		const float armCenterX = (armStartX + swingX) * 0.5f;

		scaleXYZ = glm::vec3(0.07f, armLen, 0.07f);
		XrotationDegrees = 0.0f;
		YrotationDegrees = 0.0f;
		ZrotationDegrees = 90.0f;
		positionXYZ = glm::vec3(armCenterX + 0.50f, armY + 0.68f, swingZ + 0.25f);
		SetTransformations(scaleXYZ, XrotationDegrees, YrotationDegrees, ZrotationDegrees, positionXYZ);
		SetShaderTexture("metal");
		m_basicMeshes->DrawCylinderMesh();

		// 2. Swivel shackle
		scaleXYZ = glm::vec3(0.085f, swivelLen, 0.085f);
		XrotationDegrees = 0.0f;
		YrotationDegrees = 0.0f;
		ZrotationDegrees = 0.0f;
		positionXYZ = glm::vec3(swingX, swivelY + 0.50f, swingZ + 0.25f);
		SetTransformations(scaleXYZ, XrotationDegrees, YrotationDegrees, ZrotationDegrees, positionXYZ);
		SetShaderColor(0.45f, 0.45f, 0.48f, 1.0f);
		m_basicMeshes->DrawCylinderMesh();

		// 3. Vertical rope / chain
		scaleXYZ = glm::vec3(0.035f, ropeLen, 0.035f);
		XrotationDegrees = 0.0f;
		YrotationDegrees = 0.0f;
		ZrotationDegrees = 0.0f;
		positionXYZ = glm::vec3(swingX, ropeCenterY + 0.20f, swingZ + 0.25f);
		SetTransformations(scaleXYZ, XrotationDegrees, YrotationDegrees, ZrotationDegrees, positionXYZ);
		SetShaderColor(0.25f, 0.25f, 0.28f, 1.0f);
		m_basicMeshes->DrawCylinderMesh();
		// 4. Upright / sideways tire (smaller scale)
		const float actualTireY = tireY + 0.55f;
		scaleXYZ = glm::vec3(0.55f, 0.55f, 0.48f);
		XrotationDegrees = 0.0f;
		YrotationDegrees = 90.0f;
		ZrotationDegrees = 0.0f;
		positionXYZ = glm::vec3(swingX, actualTireY + 0.30f, swingZ + 0.25f);
		SetTransformations(scaleXYZ, XrotationDegrees, YrotationDegrees, ZrotationDegrees, positionXYZ);
		SetShaderColor(0.15f, 0.15f, 0.17f, 1.0f);
		SetShaderTexture("tire");
		m_basicMeshes->DrawTorusMesh();


		//Connecting the rope to the tire

		auto SetCylinderBetweenPoints = [&](const glm::vec3& startPt, const glm::vec3& endPt, float radius)
			{
				glm::vec3 delta = endPt - startPt;
				float length = glm::length(delta);
				if (length < 1e-5f) return;

				glm::vec3 dir = glm::normalize(delta);
				glm::vec3 mid = 0.5f * (startPt + endPt);

				float pitchRad = std::asin(glm::clamp(-dir.z, -1.0f, 1.0f));
				float yawRad = std::atan2(dir.x, dir.y);

				scaleXYZ = glm::vec3(radius, length, radius);
				XrotationDegrees = glm::degrees(pitchRad);
				YrotationDegrees = glm::degrees(yawRad);
				ZrotationDegrees = 0.0f;
				positionXYZ = mid;

				SetTransformations(scaleXYZ, XrotationDegrees, YrotationDegrees, ZrotationDegrees, positionXYZ);
			};

		// Lower swivel shackle above the tire
		const float lowerSwivelY = swivelY - 0.75f;
		scaleXYZ = glm::vec3(0.085f, swivelLen, 0.085f);
		XrotationDegrees = 0.0f;
		YrotationDegrees = 0.0f;
		ZrotationDegrees = 0.0f;
		positionXYZ = glm::vec3(swingX, lowerSwivelY - 0.05f, swingZ + 0.25f);
		SetTransformations(scaleXYZ, XrotationDegrees, YrotationDegrees, ZrotationDegrees, positionXYZ);
		SetShaderColor(0.45f, 0.45f, 0.48f, 1.0f);
		m_basicMeshes->DrawCylinderMesh();

		// Shared tire & knot coordinates
		const glm::vec3 tireCenter(swingX, actualTireY, swingZ + 0.25f);
		const glm::vec3 knotPt(tireCenter.x, tireCenter.y + 0.85f, tireCenter.z);
		const glm::vec3 lowerShacklePt(swingX, lowerSwivelY, swingZ + 0.25f);

		SetShaderColor(0.76f, 0.66f, 0.48f, 1.0f); // Rope color

		// Lead rope from knot up to lower shackle
		SetCylinderBetweenPoints(knotPt, lowerShacklePt, 0.015f);
		m_basicMeshes->DrawCylinderMesh();


		///////////////////////////////////////////////////
	   ////////////////Climbing Ladder ///////////////////
	   ///////////////////////////////////////////////////

	   // Climbing wall built from a scaled cube (adjust X, Y, Z, scale, and tilt angle to match your layout)
		const float wallWidth = 1.0f;  // Width across one axis
		const float wallThickness = 0.14f; // Solid board/panel thickness
		const float wallHeight = 4.0f;  // Height from ground up toward deck/platform

		const float wallX = -0.8f;              // Adjust to your climbing wall's X position
		const float wallZ = 0.5f;               // Adjust to your climbing wall's Z position
		const float wallCenterY = wallHeight * 0.5f;

		scaleXYZ = glm::vec3(wallWidth, wallHeight, wallThickness);
		XrotationDegrees = -15.0f; // Slight lean/angle for climbing (0.0f for straight vertical)
		YrotationDegrees = 0.0f;
		ZrotationDegrees = 0.0f;
		positionXYZ = glm::vec3(wallX - 0.7f, wallCenterY + 1.00f, wallZ + 0.70f);

		SetTransformations(scaleXYZ, XrotationDegrees, YrotationDegrees, ZrotationDegrees, positionXYZ);
		SetShaderTexture("climbingwall");
		m_basicMeshes->DrawBoxMesh();


		////////////////////////////////////////////
		//////////////////Slide////////////////////
		//////////////////////////////////////////
		const glm::vec3 startTopPos(-1.35f, deckY + 0.90f, -0.75f); // Top entry aligned near railing (-Z)
		const glm::vec3 endBottomPos(-1.35f, 0.75f, -7.2f);       // Bottom exit above ground (-Z)
		const float tubeRadius = 0.38f;

		// Taller oval tunnel proportions
		const float ringWidthX = tubeRadius * 1.05f;
		const float ringHeightY = tubeRadius * 1.35f;
		const float ringRimZ = tubeRadius * 0.45f;
		const float ringStep = 0.065f;


		// 1. Main sloped torus tunnel with yellow entry & exit rims
		glm::vec3 slopeDelta = endBottomPos - startTopPos;
		float slopeLength = glm::length(slopeDelta);
		float slopeHorizDist = std::sqrt(slopeDelta.x * slopeDelta.x + slopeDelta.z * slopeDelta.z);
		float slopeDrop = -slopeDelta.y;
		float slopeAngleDeg = glm::degrees(std::atan2(slopeDrop, slopeHorizDist));
		float slopeYawDeg = glm::degrees(std::atan2(-slopeDelta.x, -slopeDelta.z));

		const int mainRingCount = std::max(1, static_cast<int>(std::ceil(slopeLength / ringStep)));
		for (int i = 0; i <= mainRingCount; ++i)
		{
			float slideT = static_cast<float>(i) / static_cast<float>(mainRingCount);
			glm::vec3 ringPos = glm::mix(startTopPos, endBottomPos, slideT);

			bool isEndRim = (i == 0 || i == mainRingCount);
			float rimBoost = isEndRim ? 1.15f : 1.0f;

			scaleXYZ = glm::vec3(ringWidthX * rimBoost, ringHeightY * rimBoost, ringRimZ);
			XrotationDegrees = 90.0f + slopeAngleDeg;
			YrotationDegrees = slopeYawDeg;
			ZrotationDegrees = 0.0f;
			positionXYZ = ringPos;

			SetTransformations(scaleXYZ, XrotationDegrees, YrotationDegrees, ZrotationDegrees, positionXYZ);
			if (isEndRim)
				SetShaderColor(0.95f, 0.75f, 0.15f, 1.0f);
			else
				SetShaderColor(0.85f, 0.22f, 0.18f, 1.0f);
			SetShaderTexture("yellow");
			m_basicMeshes->DrawTorusMesh();

		}
	}
//Samantha Beaulieu