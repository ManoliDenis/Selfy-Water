#include "perceptron.h"
#include <stdio.h>
#include <math.h>

#define PERCEPTRON_LEARNING_RATE 0.1
#define RETRIAL_RATE_MAX 10000
#define MAX_ADMISIBLE_MISTAKES 1
#define DEBUG 0
/* Tools */

/* Perceptron specific functions */
/* WARNING: DANGEROUS FUNCTIONS, BEWARE OF DATA ALLOCATIONS */


void Perceptron::train_perceptron_probability(double *data, unsigned int size)
{
    this->is_training = true;
    this->train_successfull = true;

    double prp_answ;   // output-ul sigmoid, între 0 și 1
    double vld_answ;   // eticheta: 0 sau 1
    double error;      // etichetă - output (zecimal!)
    double slope;      // panta sigmoidului
    unsigned int mistakes = 0;

    if(data == nullptr || size < 1 || (size % (this->nx + 1)) != 0)
    {
        this->train_successfull = false;
        this->is_training = false;
        return;
    }

    for(int epoch = 0; epoch < RETRIAL_RATE_MAX; ++epoch)
    {
        mistakes = 0;
        for(unsigned int i = 0; i < size; i += (this->nx + 1))
        {
            prp_answ = ask_perceptron_probability(data + i);
            vld_answ = (*(data + i + nx) >= 0.5) ? 1.0 : 0.0;

            error = vld_answ - prp_answ;
            slope = prp_answ * (1.0 - prp_answ);

            // greșeală = output-ul e de partea greșită a lui 0.5
            mistakes += ((prp_answ >= 0.5) != (vld_answ >= 0.5)) ? 1 : 0;

            for(unsigned int j = 0; j < nx; ++j)
                this->w[j] += PERCEPTRON_LEARNING_RATE * error * slope * (*(data + i + j));
            this->spark_th -= PERCEPTRON_LEARNING_RATE * error * slope;
        }

        if(DEBUG)
            printf("Epoch: %d | Mistakes: %u\n", epoch, mistakes);
       // if(mistakes < MAX_ADMISIBLE_MISTAKES) break;
    }

    this->is_trained_enough = (mistakes < MAX_ADMISIBLE_MISTAKES);
    this->is_training = false;
}

// Every questions resets the validity of the answer
// Disclaimer: If you intend to use the answers of this perceptron in an accurate needing environment always check it's validity bit
// WARNING: Deprecated functionality will be removed soon

double Perceptron::ask_perceptron_probability(double *inputs)
{
    this->is_answer_valid = true;
    if(inputs == nullptr) { this->is_answer_valid = false; return false;}
    
    double cm_spark = 0;

    for(int i=0; i<nx; ++i)
        cm_spark+= inputs[i]*this->w[i];

    cm_spark -= this->spark_th;

    return 1.0/(1 + exp(-cm_spark));     
}

// Returns in the form of a char a byte where each bit recalls the current state of the perceptron
/*
    LSF
        bool is_training = false; 
        bool is_own_memory_weight = false;
        bool train_successfull = false ; 
        bool is_answer_valid = false; 
        bool is_trained_enough = false; 
    MSF
*/
unsigned char Perceptron::perceptron_state()
{
    return (unsigned char)((is_training<<0) | (is_own_memory_weight<<1) | (train_successfull<<2) | (is_answer_valid<<3) | (is_trained_enough<<4));
}

// Getter for a specific  weight
double Perceptron::get_weight(unsigned int i){ return this->w[i%this->nx];}
// Getter for the threshold
double Perceptron::get_threshold(){return this->spark_th;}

/* Class instantiation specific functions */

// Constructor: 0 params
// One Weight on 1, one entry , nx=1
Perceptron::Perceptron()
{
    this->nx = 1;
    this->w = new double[nx]{1};
    this->is_own_memory_weight = true;
    this->spark_th = 1;
}
// Constructor: 3 params
// nx, Weights,  nx Entries
// nx -> number of inputs
// w -> a weight array
// threshold -> maximum value de cummulative sum must reach until a verdict
// deep_copy -> chooses if the weight's should be coppied into a safer memory space or not (this will help with stability yet it's faster not to do it) 
Perceptron::Perceptron(int nx, double *w, double threshold, bool deep_copy)
{
    if(nx<1) nx = 1; // If the size of perceptron is not existent declare a small one 
    this->nx = nx;
    this->spark_th = threshold;


    if(deep_copy) // Deep copy
    {
        this->is_own_memory_weight = true;
        this->w = new double[nx];
        if(w != nullptr)
        {
            for(int i=0;i<nx;++i)
                this->w[i] = w[i];
        }
        else 
            for(int i=0;i<nx;++i)
                this->w[i] = 1;   

    }
    else // Shallow copy
    {
        this->is_own_memory_weight = false;
        
        if(w == nullptr)
        {  
             this->w = new double[nx];
            for(int i=0;i<nx;++i)
                this->w[i] = 1;
            this->is_own_memory_weight = true;   
        }
        else 
            this->w = w; 

    }
}
//Destructor
Perceptron::~Perceptron()
{
    if(this->is_own_memory_weight)
        delete[] w;
    this->w = 0;
}