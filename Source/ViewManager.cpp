///////////////////////////////////////////////////////////////////////////////
// viewmanager.h
// ============
// manage the viewing of 3D objects within the viewport
//
//  AUTHOR: Brian Battersby - SNHU Instructor / Computer Science
//	Created for CS-330-Computational Graphics and Visualization, Nov. 1st, 2023
///////////////////////////////////////////////////////////////////////////////

#include "ViewManager.h"
#include "../Utilities/camera.h" 

// GLM Math Header inclusions
#include <glm/glm.hpp>
#include <glm/gtx/transform.hpp>
#include <glm/gtc/type_ptr.hpp>    

// declaration of the global variables and defines
namespace
{
	// Variables for window width and height
	const int WINDOW_WIDTH = 1000;
	const int WINDOW_HEIGHT = 800;
	const char* g_ViewName = "view";
	const char* g_ProjectionName = "projection";

	// camera object used for viewing and interacting with
	// the 3D scene
	Camera* g_pCamera = nullptr;

	// these variables are used for mouse movement processing
	float gLastX = WINDOW_WIDTH / 2.0f;
	float gLastY = WINDOW_HEIGHT / 2.0f;
	bool gFirstMouse = true;

	// time between current frame and last frame
	float gDeltaTime = 0.0f; 
	float gLastFrame = 0.0f;

	// the following variable is false when orthographic projection
	// is off and true when it is on
	bool bOrthographicProjection = false;
}

/***********************************************************
 *  ViewManager()
 *
 *  The constructor for the class
 ***********************************************************/
ViewManager::ViewManager(
	ShaderManager *pShaderManager)
{
	// initialize the member variables
	m_pShaderManager = pShaderManager;
	m_pWindow = NULL;
	g_pCamera = new Camera();
	// default camera view parameters
	g_pCamera->Position = glm::vec3(0.0f, 5.0f, 12.0f);
	g_pCamera->Front = glm::vec3(0.0f, -0.5f, -2.0f);
	g_pCamera->Up = glm::vec3(0.0f, 1.0f, 0.0f);
	g_pCamera->Zoom = 80;
}

/***********************************************************
 *  ~ViewManager()
 *
 *  The destructor for the class
 ***********************************************************/
ViewManager::~ViewManager()
{
	// free up allocated memory
	m_pShaderManager = NULL;
	m_pWindow = NULL;
	if (NULL != g_pCamera)
	{
		delete g_pCamera;
		g_pCamera = NULL;
	}
}

/***********************************************************
 *  CreateDisplayWindow()
 *
 *  Purpose: Creates the main GLFW display window, activates
 *  its OpenGL context, and registers mouse/scroll callbacks
 *  and blending state.
 *  Why: Centralizes window initialization and input callback
 *  setup in one place before rendering begins.
 ***********************************************************/
GLFWwindow* ViewManager::CreateDisplayWindow(const char* windowTitle)
{
	GLFWwindow* window = nullptr;

	// Create the displayed OpenGL window using configured width and height
	window = glfwCreateWindow(
		WINDOW_WIDTH,
		WINDOW_HEIGHT,
		windowTitle,
		NULL, NULL);
	if (window == NULL)
	{
		std::cout << "Failed to create GLFW window" << std::endl;
		glfwTerminate();
		return NULL;
	}

	// Make this window's OpenGL context current so subsequent GL calls apply to it
	glfwMakeContextCurrent(window);

	// Optional: uncomment to lock and hide cursor for continuous free-look
	//glfwSetInputMode(window, GLFW_CURSOR, GLFW_CURSOR_DISABLED);

	// Register cursor movement callback so moving the mouse rotates camera orientation
	glfwSetCursorPosCallback(window, &ViewManager::Mouse_Position_Callback);

	// Register scroll wheel callback so scrolling adjusts camera movement speed
	glfwSetScrollCallback(window, &ViewManager::Mouse_Scroll_Wheel_Callback);

	// Enable alpha blending once so transparent scene elements render properly
	glEnable(GL_BLEND);
	glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);

	// Store window pointer on ViewManager for keyboard polling and lifetime tracking
	m_pWindow = window;

	return(window);
}

/***********************************************************
 *  Mouse_Position_Callback()
 *
 *  This method is automatically called from GLFW whenever
 *  the mouse is moved within the active GLFW display window.
 ***********************************************************/
void ViewManager::Mouse_Position_Callback(GLFWwindow* window, double xMousePos, double yMousePos)
{
	// Initialize baseline on the first cursor callback so the camera doesn't jump
	if (gFirstMouse)
	{
		gLastX = xMousePos;
		gLastY = yMousePos;
		gFirstMouse = false;
	}

	// Calculate cursor movement delta since the last callback
	float xOffset = static_cast<float>(xMousePos - gLastX);
	float yOffset = static_cast<float>(gLastY - yMousePos);

	gLastX = xMousePos;
	gLastY = yMousePos;

	if (NULL != g_pCamera)
	{
		g_pCamera->ProcessMouseMovement(xOffset, yOffset);
	}
}

/***********************************************************
 *  Mouse_Scroll_Wheel_Callback()
 *
 *  Purpose: Adjusts camera movement speed in response to
 *  mouse scroll wheel input.
 *  Why: Allows speeding up across wide areas or slowing down
 *  for detailed inspection of scene elements.
 ***********************************************************/
void ViewManager::Mouse_Scroll_Wheel_Callback(GLFWwindow* window, double xOffset, double yOffset)
{

	// Guard against null camera pointer before adjusting speed
	if (NULL == g_pCamera)
	{
		return;
	}

	// Increase speed when scrolling up (yOffset is greater than 0) and decrease when scrolling down (yOffset is less than 0)
	// Why: Gives intuitive speed control when flying across or inspecting the 3D scene
	g_pCamera->MovementSpeed += static_cast<float>(yOffset) * 0.5f;

	// Clamp so movement never stalls or becomes too fast
	if (g_pCamera->MovementSpeed < 0.5f)
	{
		g_pCamera->MovementSpeed = 0.5f;
	}
	if (g_pCamera->MovementSpeed > 25.0f)
	{
		g_pCamera->MovementSpeed = 25.0f;
	}
}

/***********************************************************
 *  ProcessKeyboardEvents()
 *
 *  Purpose: Reads real-time keyboard states every frame to
 *  navigate the camera across depth (W/S), horizontally
 *  (A/D), and vertically (Q/E), or close the window (ESC).
 *  Why: Polling held key states per frame enables smooth,
 *  continuous movement across all three axes rather than
 *  requiring repeated single-key taps.
 *  ***Note***: Because movement depends on gDeltaTime, make sure
 *  PrepareSceneView() updates gDeltaTime each frame before
 *  calling this method so velocity does not become zero or
 *  frame-rate dependent.
 ***********************************************************/
void ViewManager::ProcessKeyboardEvents()
{
	// Allow pressing ESC to request window closure for a clean exit from the app
	if (glfwGetKey(m_pWindow, GLFW_KEY_ESCAPE) == GLFW_PRESS)
	{
		glfwSetWindowShouldClose(m_pWindow, true);
	}

	// Null-pointer guard: exit early if g_pCamera has not been created yet so we
	// never dereference an invalid pointer and crash the program
	if (NULL == g_pCamera)
	{
		return;
	}

	// Compute frame-scaled travel distance (velocity) so holding a key moves the
	// same distance per second on high-FPS and low-FPS hardware
	float velocity = g_pCamera->MovementSpeed * gDeltaTime;

	// Depth navigation (forward): move along Front so W advances in the exact
	// direction the camera is currently facing
	if (glfwGetKey(m_pWindow, GLFW_KEY_W) == GLFW_PRESS)
	{
		g_pCamera->Position += g_pCamera->Front * velocity;
	}

	// Depth navigation (backward): move opposite Front so S pulls the camera back
	// to frame wider views or back away from objects
	if (glfwGetKey(m_pWindow, GLFW_KEY_S) == GLFW_PRESS)
	{
		g_pCamera->Position -= g_pCamera->Front * velocity;
	}

	// Horizontal navigation (left): subtract Right so panning left stays aligned
	// with the viewer's screen orientation rather than world X
	if (glfwGetKey(m_pWindow, GLFW_KEY_A) == GLFW_PRESS)
	{
		g_pCamera->Position -= g_pCamera->Right * velocity;
	}

	// Horizontal navigation (right): add Right so panning right matches the user's
	// right side regardless of how the camera is rotated
	if (glfwGetKey(m_pWindow, GLFW_KEY_D) == GLFW_PRESS)
	{
		g_pCamera->Position += g_pCamera->Right * velocity;
	}

	// Vertical navigation (up): add Up so the camera can rise higher in the scene
	// (Note: if your project expects Q = down and E = up, swap + and - on Q/E)
	if (glfwGetKey(m_pWindow, GLFW_KEY_Q) == GLFW_PRESS)
	{
		g_pCamera->Position += g_pCamera->Up * velocity;
	}

	// Vertical navigation (down): subtract Up so the camera can descend toward
	// lower ground levels or inspect lower details
	if (glfwGetKey(m_pWindow, GLFW_KEY_E) == GLFW_PRESS)
	{
		g_pCamera->Position -= g_pCamera->Up * velocity;

		// Switch to perspective display mode when 'P' is pressed
		if (glfwGetKey(m_pWindow, GLFW_KEY_P) == GLFW_PRESS)
		{
			m_bUseOrtho = false;
		}

		// Switch to orthographic display mode when 'O' is pressed
		if (glfwGetKey(m_pWindow, GLFW_KEY_O) == GLFW_PRESS)
		{
			m_bUseOrtho = true;
		}
	}
}

//***********************************************************
//*PrepareSceneView()
// Purpose: Updates per - frame timing, processes keyboard
// input(including P / O projection switching), and sends
//the view, projection, and camera position uniforms to
//the active shader.
//Why : Keeps camera timing, movement / mode keys, and
//matrix updates in one ordered per - frame pass so the
//selected projection mode is not overwritten.
// **********************************************************/
void ViewManager::PrepareSceneView()
{
	glm::mat4 view = glm::mat4(1.0f);
	glm::mat4 projection = glm::mat4(1.0f);

	// Update per-frame delta time first so movement speed stays frame-rate independent
	float currentFrame = glfwGetTime();
	gDeltaTime = currentFrame - gLastFrame;
	gLastFrame = currentFrame;

	// Process movement and P/O projection keys before building matrices for this frame
	ProcessKeyboardEvents();

	// Guard camera pointer before reading view matrix, zoom, or position
	if (NULL != g_pCamera)
	{
		view = g_pCamera->GetViewMatrix();
	}

	float aspect = static_cast<float>(WINDOW_WIDTH) / static_cast<float>(WINDOW_HEIGHT);

	if (m_bUseOrtho)
	{
		// Orthographic display (O key): keeps parallel lines parallel without depth foreshortening
		float orthoHeight = 10.0f;
		float orthoWidth = orthoHeight * aspect;

		projection = glm::ortho(
			-orthoWidth, orthoWidth,
			-orthoHeight, orthoHeight,
			0.1f, 100.0f);
	}
	else
	{
		// Perspective display (P key): applies depth foreshortening using camera FOV (Zoom)
		float fov = (NULL != g_pCamera) ? glm::radians(g_pCamera->Zoom) : glm::radians(45.0f);
		projection = glm::perspective(fov, aspect, 0.1f, 100.0f);
	}

	// Send updated matrices and camera position to the shader manager
	if (NULL != m_pShaderManager)
	{
		m_pShaderManager->setMat4Value(g_ViewName, view);
		m_pShaderManager->setMat4Value(g_ProjectionName, projection);

		if (NULL != g_pCamera)
		{
			m_pShaderManager->setVec3Value("viewPosition", g_pCamera->Position);
		}
	}
}

//Samantha Beaulieu