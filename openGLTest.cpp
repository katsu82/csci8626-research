
#include<glad/glad.h>
#include<GLFW/glfw3.h>
#include <iostream>
#include <vector>
#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>
#include <chrono>
#include "particle.h"
#include "file_util.h"
#define STB_IMAGE_IMPLEMENTATION
#include "stb_image.h"


void framebuffer_size_callback(GLFWwindow* window, int width, int height);
void processInput(GLFWwindow *window);

//settings
const unsigned int SCR_WIDTH = 800;
const unsigned int SCR_HEIGHT = 600;
unsigned int shaderProgram, terrainShaderProgram;
unsigned int VBO, VAO, EBO;//Array objectsVAO;
int width, height, channels;
unsigned int terrainVAO, terrainVBO, terrainEBO;

const char *vertexShaderSource = load_file("vertexShader.glsl");

const char *fragmentShaderSource = load_file("fragmentShader.glsl");

const char *terrainVertexShaderSource = load_file("terrainShader.glsl");
const char *terrainFragmentShaderSource = load_file("terrainFragShader.glsl");

GLFWwindow* window;
glm::mat4 projection;
glm::mat4 view;
//glm::mat4 model;
std::vector<Particle> particles;
auto lastTime = std::chrono::steady_clock::now();

struct Vertex {
    float x, y, z;
};

std::vector<Vertex> loadHeightmapMesh(const char* filepath, float heightScale) {
    // Force 1 channel (grayscale)
    unsigned char* data = stbi_load(filepath, &width, &height, &channels, 0);
    
    std::vector<Vertex> vertices;
    if (!data) return vertices;

    vertices.reserve(width * height);

    for (int z = 0; z < height; ++z) {
        for (int x = 0; x < width; ++x) {
            unsigned char pixelValue = data[z * width + x];
            // Normalize 0-255 to 0.0-1.0 and scale
            float y = (pixelValue / 255.0f) * heightScale; 
            
            // Center mesh around (0,0)
            vertices.push_back({
                static_cast<float>(x) - width / 2.0f,
                y,
                static_cast<float>(z) - height / 2.0f
            });
        }
    }

    stbi_image_free(data);
    return vertices;
}

std::vector<Vertex> terrainVertices = loadHeightmapMesh("heightmap_example.png", 100);

void initializeParticles()
{
	for(int i = 0; i < 100; i++)
	{
		//particle position
		float randomPosX = ((20 - -20) * (float) rand() / (RAND_MAX + 1)) + -5;
		//float randomPosY = ((5 - -5) * (float) rand() / (RAND_MAX + 1)) + -5;
		float randomPosZ = ((5 - -5) * (float) rand() / (RAND_MAX + 1)) + -5;
		Vector3 pos = Vector3{randomPosX, 100, randomPosZ};

		/*
		float randomScale1 = ((3 - 0.3) * (float) rand() / (RAND_MAX + 1)) + 0;
		float randomScale2 = ((3 - 0.3) * (float) rand() / (RAND_MAX + 1)) + 0;
		float randomScale3 = ((3 - 0.3) * (float) rand() / (RAND_MAX + 1)) + 0;
		Vector3 sc = Vector3{randomScale1, randomScale2, randomScale3};
		*/
		
		//scale of particles
		Vector3 sc = Vector3{1, 1, 1};

		//particle orientation
		float randomOrient1 = ((glm::pi<float>() - -glm::pi<float>()) * (float) rand() / (RAND_MAX + 1)) + -3.14;
		float randomOrient2 = ((glm::pi<float>() - -glm::pi<float>()) * (float) rand() / (RAND_MAX + 1)) + -3.14;
		float randomOrient3 = ((glm::pi<float>() - -glm::pi<float>()) * (float) rand() / (RAND_MAX + 1)) + -3.14;
		Vector3 orient = Vector3{randomOrient1, randomOrient2, randomOrient3};

		/*float randomColorR = ((1.0f - 0.0f) * (float) rand() / (RAND_MAX + 1)) + 0.0f;
		float randomColorG = ((1.0f - 0.0f)* (float) rand() / (RAND_MAX + 1)) + 0.0f;
		float randomColorB = ((1.0f - 0.0f) * (float) rand() / (RAND_MAX + 1)) + 0.0f;
		float randomColorA = ((1.0f - 0.0f) * (float) rand() / (RAND_MAX + 1)) + 0.0f;
		
		glm::vec4 col = glm::vec4(randomColorR, randomColorG, randomColorB, randomColorA);
		*/
		//color of particles
		glm::vec4 col = glm::vec4(1.0f, 1.0f, 1.0f, 1.0f);
		particles.emplace_back(pos, sc, orient, col);
	}
}


bool initialize()
{
	if (!glfwInit())
	{
		std::cout << "Failed to initialize GLFW" << std::endl;
		return false;
	}

	glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 3);
	glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 3);
	glfwWindowHint(GLFW_OPENGL_PROFILE, GLFW_OPENGL_CORE_PROFILE);

	window = glfwCreateWindow(SCR_WIDTH, SCR_HEIGHT, "Avalanche Model", nullptr, nullptr);
	glfwMakeContextCurrent(window);

	glfwSetFramebufferSizeCallback(window, framebuffer_size_callback);

	if(!gladLoadGLLoader((GLADloadproc)glfwGetProcAddress))
	{
		glfwTerminate();
		return false;
	}

	view = glm::lookAt(glm::vec3(0, 100, -60), glm::vec3(0, 0, 0), glm::vec3(0, 1, 0));
	projection = glm::perspective(glm::radians(80.0f), float(SCR_WIDTH/SCR_HEIGHT), 1.0f, 400.0f);
	//model = glm::translate(glm::mat4(1.0f), glm::vec3(0, 1, 0));

	//build and compile shader program
	unsigned int vertexShader = glCreateShader(GL_VERTEX_SHADER);
	glShaderSource(vertexShader, 1, &vertexShaderSource, nullptr);
	glCompileShader(vertexShader);

	//check for shader compilation errors
	int success;
	char infoLog[512];
	glGetShaderiv(vertexShader, GL_COMPILE_STATUS, &success);
	if(!success)
	{
		glGetShaderInfoLog(vertexShader, 512, nullptr, infoLog);
		std::cout << "ERROR::SHADER::VERTEX::COMPILATION_FAILED\n" << infoLog << std::endl;
		return false;
	}

	//fragment shader
	unsigned int fragmentShader = glCreateShader(GL_FRAGMENT_SHADER);
	glShaderSource(fragmentShader, 1, &fragmentShaderSource, nullptr);
	glCompileShader(fragmentShader);
	//check for shader compile errors
	glGetShaderiv(fragmentShader, GL_COMPILE_STATUS, &success);
	if(!success)
	{
		glGetShaderInfoLog(fragmentShader, 512, nullptr, infoLog);
		std::cout << "ERROR::SHADER::FRAGMENT::COMPILATION_FAILED\n" << infoLog << std::endl;
		return false;
	}

	//link the shaders
	shaderProgram = glCreateProgram();
	glAttachShader(shaderProgram, vertexShader);
	glAttachShader(shaderProgram, fragmentShader);
	glLinkProgram(shaderProgram);
	//check for linking errors
	glGetProgramiv(shaderProgram, GL_LINK_STATUS, &success);
	if(!success)
	{
		glGetProgramInfoLog(shaderProgram, 512, nullptr, infoLog);
		std::cout << "ERROR::SHADER::PROGRAM::LINKING_FAILED\n" << infoLog << std::endl;
		return false;
	}

	glDeleteShader(vertexShader);
	glDeleteShader(fragmentShader);

	/**********terrain shaders **********************/
	//build and compile shader program
	unsigned int terrainVertexShader = glCreateShader(GL_VERTEX_SHADER);
	glShaderSource(terrainVertexShader, 1, &terrainVertexShaderSource, nullptr);
	glCompileShader(terrainVertexShader);

	//check for shader compilation errors
	int tSuccess;
	char tInfoLog[512];
	glGetShaderiv(terrainVertexShader, GL_COMPILE_STATUS, &tSuccess);
	if(!tSuccess)
	{
		glGetShaderInfoLog(terrainVertexShader, 512, nullptr, tInfoLog);
		std::cout << "ERROR::SHADER::VERTEX::COMPILATION_FAILED\n" << tInfoLog << std::endl;
		return false;
	}

	//fragment shader
	unsigned int terrainFragmentShader = glCreateShader(GL_FRAGMENT_SHADER);
	glShaderSource(terrainFragmentShader, 1, &terrainFragmentShaderSource, nullptr);
	glCompileShader(terrainFragmentShader);
	//check for shader compile errors
	glGetShaderiv(terrainFragmentShader, GL_COMPILE_STATUS, &tSuccess);
	if(!tSuccess)
	{
		glGetShaderInfoLog(terrainFragmentShader, 512, nullptr, tInfoLog);
		std::cout << "ERROR::SHADER::FRAGMENT::COMPILATION_FAILED\n" << tInfoLog << std::endl;
		return false;
	}

	//link the shaders
	terrainShaderProgram = glCreateProgram();
	glAttachShader(terrainShaderProgram, terrainVertexShader);
	glAttachShader(terrainShaderProgram, terrainFragmentShader);
	glLinkProgram(terrainShaderProgram);
	//check for linking errors
	glGetProgramiv(terrainShaderProgram, GL_LINK_STATUS, &tSuccess);
	if(!tSuccess)
	{
		glGetProgramInfoLog(terrainShaderProgram, 512, nullptr, tInfoLog);
		std::cout << "ERROR::SHADER::PROGRAM::LINKING_FAILED\n" << tInfoLog << std::endl;
		return false;
	}

	glDeleteShader(terrainVertexShader);
	glDeleteShader(terrainFragmentShader);

	float vertices[] = {
		1.0f, 1.0f, -0.0f,
		1.0f, -1.0f, -0.0f,
		-1.0f, -1.0f, -0.0f,
		-1.0f, 1.0f, -0.0f
	};

	unsigned int indices[] = {
		0, 1, 3, //first Triangle
		1, 2, 3 //second Triangle
	};

	std::vector<unsigned int> terrainIndices;
	for (unsigned int i = 0; i < height - 1; i++) {
    	for (unsigned int j = 0; j < width; j++) {
      	  for (unsigned int k = 0; k < 2; k++) {
            terrainIndices.push_back(j + width * (i + k));
       	  }
    	}
	}
	//array binding for terrain
	glGenVertexArrays(1, &terrainVAO);
	glGenBuffers(1, &terrainVBO);
	glGenBuffers(1, &terrainEBO);

	glBindVertexArray(terrainVAO);
	glBindBuffer(GL_ARRAY_BUFFER, terrainVBO);
	glBufferData(GL_ARRAY_BUFFER, terrainVertices.size() * sizeof(float), terrainVertices.data(), GL_STATIC_DRAW);

	glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, terrainEBO);
	glBufferData(GL_ELEMENT_ARRAY_BUFFER, terrainIndices.size() * sizeof(unsigned int), terrainIndices.data(), GL_STATIC_DRAW);


	//position attribute
	glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, 3 * sizeof(float), (void*)(0*sizeof(float)));
	glEnableVertexAttribArray(0);

	//array binding for particles
	glGenVertexArrays(1, &VAO);
	glGenBuffers(1, &VBO);
	glGenBuffers(1, &EBO);

	glBindVertexArray(VAO);
	glBindBuffer(GL_ARRAY_BUFFER, VBO);
	glBufferData(GL_ARRAY_BUFFER, sizeof(vertices), vertices, GL_STATIC_DRAW);

	glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, EBO);
	glBufferData(GL_ELEMENT_ARRAY_BUFFER, sizeof(indices), indices, GL_STATIC_DRAW);


	//position attribute
	glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, 3 * sizeof(float), (void*)nullptr);
	glEnableVertexAttribArray(0);
	initializeParticles();


	return true;
}

void cleanup()
{
	glDeleteVertexArrays(1, &VAO);
    glDeleteBuffers(1, &VBO);
    glDeleteBuffers(1, &EBO);
    glDeleteProgram(shaderProgram);

	glDeleteVertexArrays(1, &terrainVAO);
    glDeleteBuffers(1, &terrainVBO);
    glDeleteBuffers(1, &terrainEBO);
    glDeleteProgram(terrainShaderProgram);
	
	glfwTerminate();
}

void render()
{
	glClearColor(0.0f, 1.0f, 0.0f, 1.0f);
	glClear(GL_COLOR_BUFFER_BIT);
	glEnable(GL_BLEND);
	glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);

	//glEnable(GL_DEPTH_TEST);

	glUseProgram(terrainShaderProgram);

//	glPolygonMode(GL_FRONT_AND_BACK, GL_LINE);

	const int numStrips = height - 1;
	const int numVertsPerStrip = width * 2;

	//glDisable(GL_DEPTH_TEST);
	for (int strip = 0; strip < numStrips; ++strip) {
    	glDrawElements(
    	    GL_TRIANGLE_STRIP,
    	    numVertsPerStrip,
    	    GL_UNSIGNED_INT,
    	    (void*)(sizeof(unsigned int) * numVertsPerStrip * strip)
    	);
	}

	
	glUseProgram(shaderProgram);

	glUniformMatrix4fv(glGetUniformLocation(shaderProgram, "P"), 1, GL_FALSE, &projection[0][0]);
	glUniformMatrix4fv(glGetUniformLocation(shaderProgram, "V"), 1, GL_FALSE, &view[0][0]);
	//glUniformMatrix4fv(glGetUniformLocation(shaderProgram, "M"), 1, GL_FALSE, &model[0][0]);

	for(auto& particle : particles)
	{
		glm::vec4 color = particle.getColor();
		//std::cout << color[0] << ", " << color[1] << ", " << color[2] << ", " << color[3] << std::endl;
		//std::cout << particle.getModel()[0][0] << std::endl;
		glUniform4f(glGetUniformLocation(shaderProgram, "color"), color[0], color[1], color[2], color[3]);
		glUniformMatrix4fv(glGetUniformLocation(shaderProgram, "M"), 1, GL_FALSE, &particle.getModel()[0][0]);

		glDrawElements(GL_TRIANGLES, 6, GL_UNSIGNED_INT, nullptr);
	}

	//glBindVertexArray(VAO);
	

	//check and call events and swap the color buffers
	glfwSwapBuffers(window);
	glfwPollEvents();
}

void update()
{
	auto currentTime = std::chrono::steady_clock::now();
	float dt = std::chrono::duration<float>(currentTime - lastTime).count();
	lastTime = currentTime;
	
	float G = -9.81f;
	float dryFriction = 0.155f;
	float dynamicFriction = 5000.0f;
	float erosionEnergy = 50.0f;
	
	for(auto& particle : particles)
	{
		particle.setVelocity(Vector3{0.5, 0.5, 0});
		
		float updateVelocityY = particle.getVelocity().y * G * dt;
		//float updateVelocityX = particle.getVelocity().x * G * dt;
		if(particle.getPosition().y <= -4)
		{
			updateVelocityY = 0;
		}
		//std::cout << "Velocity: " << updateVelocityY << std::endl;
		//std::cout << "Delta Time: " << dt << std::endl;
		particle.setPosition(Vector3{particle.getPosition().x, particle.getPosition().y + updateVelocityY, particle.getPosition().z});
		//std::cout << particle.getPosition().y << std::endl;
		particle.update();
	}
}

int main()
{
	if(!initialize())
	{
		return -1;
	}

	//glClearColor(0.25f, 0.5f, 0.75f, 1.0f);

	//render loop
	while(!glfwWindowShouldClose(window))
	{

		processInput(window);
		update();
		render();		
		
	}

	cleanup();

	return 0;
}

void processInput(GLFWwindow *window)
{
    if (glfwGetKey(window, GLFW_KEY_ESCAPE) == GLFW_PRESS)
        glfwSetWindowShouldClose(window, true);
}

void framebuffer_size_callback(GLFWwindow* window, int width, int height)
{
    // make sure the viewport matches the new window dimensions; note that width and 
    // height will be significantly larger than specified on retina displays.
    glViewport(0, 0, width, height);
}