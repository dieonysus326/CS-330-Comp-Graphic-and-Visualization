///////////////////////////////////////////////////////////////////////////////
// viewmanager.h
// ============
// manage the viewing of 3D objects within the viewport
//
//  AUTHOR: Brian Battersby - SNHU Instructor / Computer Science
//	Created for CS-330-Computational Graphics and Visualization, Nov. 1st, 2023
///////////////////////////////////////////////////////////////////////////////

#include "ViewManager.h"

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

	// multiplier for the camera movement speed; the scroll wheel
	// changes it, and 1.0 is the camera's normal speed
	float gSpeedMultiplier = 1.0f;

	// how much one scroll wheel step changes the speed, and the
	// limits that keep the speed in a usable range
	const float SPEED_STEP = 0.25f;
	const float MIN_SPEED_MULTIPLIER = 0.25f;
	const float MAX_SPEED_MULTIPLIER = 5.0f;

	// half the height of the orthographic view box; large enough to
	// fit the whole desk scene from the starting camera position
	const float ORTHO_SIZE = 8.0f;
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
	// default camera view parameters; the camera starts in front of
	// the desk and above it, looking down at all four objects
	g_pCamera->Position = glm::vec3(0.0f, 7.0f, 16.0f);
	// Front matches the camera's starting yaw (-90) and pitch (-20), so
	// the first mouse movement does not snap the view to a new direction
	g_pCamera->Yaw = -90.0f;
	g_pCamera->Pitch = -20.0f;
	g_pCamera->Front = glm::vec3(0.0f, -0.342f, -0.940f);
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
 *  This method is used to create the main display window.
 ***********************************************************/
GLFWwindow* ViewManager::CreateDisplayWindow(const char* windowTitle)
{
	GLFWwindow* window = nullptr;

	// try to create the displayed OpenGL window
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
	glfwMakeContextCurrent(window);

	// tell GLFW to capture all mouse events
	glfwSetInputMode(window, GLFW_CURSOR, GLFW_CURSOR_DISABLED);

	// this callback is used to receive mouse moving events
	glfwSetCursorPosCallback(window, &ViewManager::Mouse_Position_Callback);

	// this callback is used to receive mouse scroll wheel events
	glfwSetScrollCallback(window, &ViewManager::Mouse_Scroll_Callback);

	// enable blending for supporting tranparent rendering
	glEnable(GL_BLEND);
	glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);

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
	// on the first mouse event, store the position so the camera
	// does not jump when the cursor first enters the window
	if (gFirstMouse)
	{
		gLastX = xMousePos;
		gLastY = yMousePos;
		gFirstMouse = false;
	}

	// how far the mouse moved since the last event; Y is reversed
	// because screen coordinates go from top to bottom
	float xOffset = xMousePos - gLastX;
	float yOffset = gLastY - yMousePos;

	// save the current position for the next event
	gLastX = xMousePos;
	gLastY = yMousePos;

	// turn the camera by the mouse offset
	g_pCamera->ProcessMouseMovement(xOffset, yOffset);
}
/***********************************************************
 *  Mouse_Scroll_Callback()
 *
 *  This method is automatically called from GLFW whenever
 *  the mouse scroll wheel is used. Scrolling up makes the
 *  camera move faster and scrolling down makes it slower.
 ***********************************************************/
void ViewManager::Mouse_Scroll_Callback(GLFWwindow* window, double xOffset, double yOffset)
{
	// change the speed by one step for each scroll wheel notch
	gSpeedMultiplier += yOffset * SPEED_STEP;

	// keep the speed inside a usable range
	if (gSpeedMultiplier < MIN_SPEED_MULTIPLIER)
	{
		gSpeedMultiplier = MIN_SPEED_MULTIPLIER;
	}
	if (gSpeedMultiplier > MAX_SPEED_MULTIPLIER)
	{
		gSpeedMultiplier = MAX_SPEED_MULTIPLIER;
	}
}


/***********************************************************
 *  ProcessKeyboardEvents()
 *
 *  This method is called to process any keyboard events
 *  that may be waiting in the event queue.
 ***********************************************************/
void ViewManager::ProcessKeyboardEvents()
{
	// close the window if the escape key has been pressed
	if (glfwGetKey(m_pWindow, GLFW_KEY_ESCAPE) == GLFW_PRESS)
	{
		glfwSetWindowShouldClose(m_pWindow, true);
	}

	// scale the frame time by the speed multiplier so the scroll
	// wheel controls how far the camera moves each frame
	float moveTime = gDeltaTime * gSpeedMultiplier;

	// W and S move the camera forward and backward
	if (glfwGetKey(m_pWindow, GLFW_KEY_W) == GLFW_PRESS)
	{
		g_pCamera->ProcessKeyboard(FORWARD, moveTime);
	}
	if (glfwGetKey(m_pWindow, GLFW_KEY_S) == GLFW_PRESS)
	{
		g_pCamera->ProcessKeyboard(BACKWARD, moveTime);
	}

	// A and D move the camera left and right
	if (glfwGetKey(m_pWindow, GLFW_KEY_A) == GLFW_PRESS)
	{
		g_pCamera->ProcessKeyboard(LEFT, moveTime);
	}
	if (glfwGetKey(m_pWindow, GLFW_KEY_D) == GLFW_PRESS)
	{
		g_pCamera->ProcessKeyboard(RIGHT, moveTime);
	}

	// Q and E move the camera up and down
	if (glfwGetKey(m_pWindow, GLFW_KEY_Q) == GLFW_PRESS)
	{
		g_pCamera->ProcessKeyboard(UP, moveTime);
	}
	if (glfwGetKey(m_pWindow, GLFW_KEY_E) == GLFW_PRESS)
	{
		g_pCamera->ProcessKeyboard(DOWN, moveTime);
	}

	// P switches to perspective (3D) view and O switches to
	// orthographic (2D) view
	if (glfwGetKey(m_pWindow, GLFW_KEY_P) == GLFW_PRESS)
	{
		bOrthographicProjection = false;
	}
	if (glfwGetKey(m_pWindow, GLFW_KEY_O) == GLFW_PRESS)
	{
		bOrthographicProjection = true;
	}
}


/***********************************************************
 *  PrepareSceneView()
 *
 *  This method is used for preparing the 3D scene by loading
 *  the shapes, textures in memory to support the 3D scene 
 *  rendering
 ***********************************************************/
void ViewManager::PrepareSceneView()
{
	glm::mat4 view;
	glm::mat4 projection;
	// where the viewer is; the shader needs it to place the
	// specular highlights
	glm::vec3 eyePosition;

	// per-frame timing
	float currentFrame = glfwGetTime();
	gDeltaTime = currentFrame - gLastFrame;
	gLastFrame = currentFrame;

	// process any keyboard events that may be waiting in the 
	// event queue
	ProcessKeyboardEvents();

	// width divided by height, used by both projections so the
	// scene is not stretched
	float aspectRatio = (GLfloat)WINDOW_WIDTH / (GLfloat)WINDOW_HEIGHT;

	// both views use the movable camera, so switching projections
	// keeps the camera in the same place and orientation
	view = g_pCamera->GetViewMatrix();
	eyePosition = g_pCamera->Position;

	if (bOrthographicProjection)
	{
		// orthographic (2D) view: a flat projection with no depth
		// shrinking, sized to fit the whole scene
		projection = glm::ortho(
			-ORTHO_SIZE * aspectRatio, ORTHO_SIZE * aspectRatio,
			-ORTHO_SIZE, ORTHO_SIZE,
			0.1f, 100.0f);
	}
	else
	{
		// perspective (3D) view: objects shrink with distance
		projection = glm::perspective(glm::radians(g_pCamera->Zoom), aspectRatio, 0.1f, 100.0f);
	}

	// if the shader manager object is valid
	if (NULL != m_pShaderManager)
	{
		// set the view matrix into the shader for proper rendering
		m_pShaderManager->setMat4Value(g_ViewName, view);
		// set the projection matrix into the shader for proper rendering
		m_pShaderManager->setMat4Value(g_ProjectionName, projection);
		// set the viewer position into the shader for the specular lighting
		m_pShaderManager->setVec3Value("viewPosition", eyePosition);
	}
}