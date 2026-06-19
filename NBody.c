#include <stdio.h>
#include <math.h>
#include <stdlib.h>
#include <time.h>






typedef struct {
    double x,y;
} vec2;

typedef struct {
    vec2 position, velocity;
    double mass;
} body;

double* randomGen(int lower, int upper, int N) {
    // Adress at which the array is saved at
    double *adress = calloc(N, sizeof(double));

    for (int i = 0; i < N; i++) {
        double val = (rand() % (upper-lower+1)) + lower;
        *(adress + i) = val;
    }
    return adress;
}

double* randomContinuous(double maxMag, int N) {
    double *adress = calloc(N, sizeof(double));

    for (int i = 0; i < N; i++) {
        if ((double)rand()/RAND_MAX > 0.5) {
            double val = maxMag * rand()/RAND_MAX ;
            *(adress + i) = val;
        }
        else {
            double val = - maxMag * rand()/RAND_MAX;
            *(adress + i) = val;
        }
    }
    return adress;
}

vec2 accelCalc(int targetIndex, body *bodies, int N, double antiSingularity, double G) {
    vec2 accel;
    accel.x = 0.0;
    accel.y = 0.0;
    double targetX = bodies[targetIndex].position.x;
    double targetY = bodies[targetIndex].position.y;
    double targetMass = bodies[targetIndex].mass;
    for (int i = 0; i < N; i++) {
        if (i == targetIndex) {
            continue;
        }
        else {
            double dx = bodies[i].position.x - targetX;
            double dy = bodies[i].position.y - targetY;
            double r = sqrt((dx * dx) + (dy * dy) + (antiSingularity));
            
            // The magnitude of the net force contribution from this body
            double aMag = G * targetMass * bodies[i].mass * (1/(r*r));
            // X component of force
            double ax = aMag * (dx/r);
            // Y component of force
            double ay = aMag * (dy/r);

            accel.x += ax;
            accel.y += ay;
        }
    }
    accel.x = accel.x / targetMass;
    accel.y = accel.y / targetMass;
    return accel;
}

// Cute little helper function to make it easier to write data to the binary file
void writeFrame(FILE *dataFile, body *bodies, int N, float *frameBuffer) {
    for (int i = 0; i < N; i++) {
        frameBuffer[2*i] = (float)bodies[i].position.x;
        frameBuffer[(2*i)+1] = (float)bodies[i].position.y;
    }
    fwrite(frameBuffer, sizeof(float), 2*N, dataFile);
}

void timeLoop(body *bodies, int N, double antiSingularity, double G, int tSteps, double dt) {
    // File to write to
    FILE *dataFile = fopen("DataOutput.bin", "wb");

    // The array storing the acceleration info for the bodies
    vec2 *accelArray = calloc(N, sizeof(vec2));

    // The array storing the positions of all the bodies, to be written to a buffer
    float * frameBuffer = calloc(2*N, sizeof(float));


    if (dataFile == NULL) {
        printf("Output file can't be created:");
    }

    /*
    When outputed to the binary file, I need to specify the value of N,
    as it determines how large each frame is in the file. So I just output the value N
    as the first item in the file.
    */

    fwrite(&N,sizeof(N),1,dataFile);
    fwrite(&tSteps,sizeof(tSteps),1,dataFile);

    // Initial conditions of the system
    writeFrame(dataFile,bodies,N,frameBuffer);


    // The main loop
    for (int i = 0; i < tSteps; i++) {

        // The first loop will calculate the acceleration acting on each body
        for (int j = 0; j < N; j++) {
            accelArray[j] = accelCalc(j, bodies, N, antiSingularity, G);
        }
        /* Loop which updates the velocity of each body, and then its position.

        a = dv/dt, so we can approximate this as a fraction and say dv = a * dt
        */
        for (int k = 0; k < N; k++) {
            bodies[k].velocity.x += dt * accelArray[k].x;
            bodies[k].velocity.y += dt * accelArray[k].y;

            // Now we can update the position of the bodies

            bodies[k].position.x += dt * bodies[k].velocity.x;
            bodies[k].position.y += dt * bodies[k].velocity.y;

            /* And finally writing this output to a file, each row will contain the state for a single body at a single time
            [xPos_0, yPos_0, xPos_1, yPos_1...]
            */
           
        }
        writeFrame(dataFile,bodies,N,frameBuffer);
    }
    fclose(dataFile);
   

}


int main() {
    // Seeding the random generation function, so it doesnt repeat values
    srand(time(NULL));
    // Simulation parameters
    int N = 100; // Number of bodies
    int tSteps = 1000;
    double antiSingularity = 0.05;
    double G = 1;
    int xMax = 100; // Maximum x distance
    int yMax = 100; // Self explanatory
    int vMax = 2; // Max velocity
    int mMax = 10; // Max mass
    int mMin = 9;
    double dt = 0.01;
    
    double *xVals = randomContinuous(xMax, N);
    double *yVals = randomContinuous(yMax, N);

    double *vxVals = randomContinuous(vMax, N);
    double *vyVals = randomContinuous(vMax, N);
    double *mVals = randomGen(mMin,mMax, N);

    // Initialise bodies loop

    body *bodies = calloc(N, sizeof(body));
    for (int i = 0; i < N; i++) {
        vec2 position, velocity;
        position.x = xVals[i];
        position.y = yVals[i];

        velocity.x = vxVals[i];
        velocity.y = vyVals[i];

        bodies[i].position = position;
        bodies[i].velocity = velocity;
        bodies[i].mass = mVals[i];
    }

    free(xVals);
    free(yVals);
    free(vxVals);
    free(vyVals);
    free(mVals);
    xVals = yVals = vxVals = vyVals = mVals = NULL;


    timeLoop(bodies,N,antiSingularity,G,tSteps,dt);
    free(bodies);

    
}