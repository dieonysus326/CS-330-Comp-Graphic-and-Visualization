CS 330: Computational Graphics and Visualization

This repository holds my final project for CS 330 at Southern New Hampshire University. The project is a 3D desk scene built in C++ with OpenGL. 
It includes a textured wooden desk, a coffee mug, a book, a pencil, and a stress ball, lit by two Phong point lights and explored with a camera that moves freely through the scene.

Contents

3D Scene ZIP folder: full Visual Studio project source, textures, and the executable
Design Decisions document: explanation of how the scene was built, how the user navigates it, and how the code is organized

Controls: W/A/S/D move forward, left, back, and right. Q/E move up and down. The mouse changes where the camera looks, and the scroll wheel speeds up or slows down movement. 
P switches to perspective view and O switches to orthographic view.

Reflection
How do I approach designing software?

This project taught me to design by breaking something complex into simple parts. Every object in the scene started as a real item on my desk, 
and I had to decide how to rebuild it from basic shapes: the mug became a cylinder with a torus handle, the pencil became two cylinders and a cone, and the book became a scaled box. 
That habit of decomposing a big problem into small, buildable pieces is the main design skill I took away from the course.

My process started with a written proposal that named every object, the shapes behind it, and a build order. 
I planned to place the plane and simple objects first, then the composite objects, then textures, and finally lighting and camera controls. 
Planning it this way meant I always had a working scene to fall back on. I will carry that approach forward into future work: plan the pieces before writing code, 
build in an order where each stage still runs, and use the design document as a checklist rather than something written after the fact.

How do I approach developing programs?

The biggest new strategy for me was working in small, testable steps and checking the result visually after each change. 
In graphics, a bug often shows up as a black screen or an object in the wrong place rather than an error message, so I learned to change one thing at a time and confirm it rendered before moving on.
When my scene loaded completely black, I traced it back to a missing texture-loading call instead of guessing at the shaders.

Iteration shaped the whole project. Each milestone built on the last, and instructor feedback directly changed my code. 
My camera milestone lost points because all of my scene logic lived in one rendering function and the camera jumped on the first mouse movement. For the final version 
I split the work into separate functions for loading textures, defining materials, setting up lights, and drawing each object, and I fixed the camera jump. Lighting took several rounds as well. 
When I found I could not modify the course's fragment shader, I tuned light positions, ambient strength, and diffuse values until the scene looked right within that constraint. Over the milestones my approach moved 
from getting something on the screen to writing code that is organized, commented, and easy to change.

How can computer science help me in reaching my goals?

Computational graphics gave me a working understanding of the math behind 3D software, including transformation matrices, coordinate spaces, texture mapping, and lighting models. 
That foundation will help in the rest of my degree because the same ideas show up in data visualization, simulations, and any course that deals with linear algebra or performance. 
It also gave me practice reading and working inside someone else's codebase, since I built on top of starter code I was not allowed to change.

Professionally, visualization is about making information easy to understand at a glance, and that applies well beyond games. In retail management I work with reports, store layouts, 
and performance dashboards every day, and knowing how visual tools are built helps me think about how data should be presented. More broadly, this project strengthened my C++ skills, my debugging discipline, 
and my ability to plan and document a project from proposal to finished product, which are all skills I want to show employers as I finish my degree.
