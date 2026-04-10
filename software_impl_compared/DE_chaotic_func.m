
function [gbest,gbestval]= DE_chaotic_func(fhd,Dimension,Particle_Number,Max_Gen,VRmin,VRmax,varargin)
%
% Copyright (c) 2015, Yarpiz (www.yarpiz.com)
% All rights reserved. Please read the "license.txt" for license terms.
%
% Project Code: YPEA107
% Project Title: Implementation of Differential Evolution (DE) in MATLAB
% Publisher: Yarpiz (www.yarpiz.com)
% 
% Developer: S. Mostapha Kalami Heris (Member of Yarpiz Team)
% 
% Contact Info: sm.kalami@gmail.com, info@yarpiz.com

% Problem Definition
% Simple Bound of Search dimension

nd=Dimension;
if size(VRmin,2)==1
    lb=VRmin*ones(1,nd);
    ub=VRmax*ones(1,nd);
else
    lb=VRmin;
    ub=VRmax;
end

% CostFunction=@(x) Sphere(x);    % Cost Function

nVar=Dimension;            % Number of Decision Variables

VarSize=[1 nVar];   % Decision Variables Matrix Size

VarMin=lb;          % Lower Bound of Decision Variables
VarMax=ub;          % Upper Bound of Decision Variables

%% DE Parameters

% MaxIt=1000;      % Maximum Number of Iterations

nPop=Particle_Number;        % Population Size

beta_min=0.2;   % Lower Bound of Scaling Factor
beta_max=0.8;   % Upper Bound of Scaling Factor

pCR=0.2;        % Crossover Probability

% Generating chaotic sequence using chaos.m 
Initial_Value = 0.2; % Initial value for chaotic sequence
Chaotic_Index = 3;  % Index for Gauss/mouse map
chaotic_seq = chaos(Chaotic_Index, Initial_Value, Max_Gen);

%% Initialization

empty_individual.Position=[];
empty_individual.Cost=[];

BestSol.Cost=inf;
fitcount = 0;
pop=repmat(empty_individual,nPop,1)
display(pop);
for i=1:nPop

    pop(i).Position=unifrnd(VarMin,VarMax,VarSize);
    
%     pop(i).Cost=CostFunction(pop(i).Position);
%     pop(i).Cost=test_functions(pop(i).Position,FN,dim);
    [pop(i).Cost,IND] = min(feval(fhd,pop(i).Position',varargin{:}));
    if pop(i).Cost<BestSol.Cost
        BestSol=pop(i);
    end
    
end
fitcount = fitcount + nPop;
BestCost=zeros(Max_Gen,1);

%% DE Main Loop
count=1;
value_DE_chaotic(count)=BestSol.Cost;
pop_divd = 2;
is_communication = 0;
for it=2:Max_Gen
 % Dynamically generate chaotic sequence
    Chaotic_Index = 3;  % Index for Gauss/mouse map
    chaotic_seq = chaos(Chaotic_Index, Initial_Value, 1);  % Generate just the next chaotic number
    chaos_value = chaotic_seq(1);  % Since we only generated one value, use it

    
    count=count+1;
    first_pop_num = round(nPop/pop_divd);
    % first population
    for i=1:first_pop_num
        x_1=pop(i).Position;
        A_1=randperm(first_pop_num);
        A_1(A_1==i)=[];
        a_1=A_1(1);
        b_1=A_1(2);
        c_1=A_1(3);

        % Mutation with chaotic sequence
        beta_1=unifrnd(beta_min,beta_max,VarSize) * chaos_value;
        y_1=pop(a_1).Position + beta_1.*(pop(b_1).Position - pop(c_1).Position);

        y_1 = max(y_1, VarMin);
        y_1 = min(y_1, VarMax);

           % Crossover
        z_1=zeros(size(x_1));
        j0_1=randi([1 numel(x_1)]);
        for j_1=1:numel(x_1)
            if j_1==j0_1 || rand<=pCR
                z_1(j_1)=y_1(j_1);
            else
                z_1(j_1)=x_1(j_1);
            end
        end
        newCost = feval(fhd,z_1',varargin{:});
        
       if newCost<pop(i).Cost
            pop(i).Position = z_1;
            pop(i).Cost = newCost;
            
            if newCost<BestSol.Cost
               BestSol=pop(i);
            end
        end
    end
    % second population
    second_pop_num = nPop -first_pop_num;
    for i=first_pop_num+1:nPop
        
        x_2=pop(i).Position;
        A_2=randperm(second_pop_num);
        A_2(A_2==i)=[];

        a=A_2(1);
        b=A_2(2);
        c=A_2(3);

        % Mutation
        % Old beta computation
        % beta=unifrnd(beta_min,beta_max);

        % New beta computation with Levy flight
        levy_step = levy(1, Dimension, 1.5);
        beta_value = beta_min + (beta_max - beta_min) * abs(levy_step); 
        y_2=pop(a).Position + beta_value.*(pop(b).Position - pop(c).Position);  % Use 'beta_value' instead of 'beta'
        y_2 = max(y_2, VarMin);
        y_2 = min(y_2, VarMax);            

        % Crossover
        z_2=zeros(size(x_2));
        j0=randi([1 numel(x_2)]);
        for j=1:numel(x_2)
            if j==j0 || rand<=pCR
                z_2(j)=y_2(j);
            else
                z_2(j)=x_2(j);
            end
        end
        
        newCost = feval(fhd,z_2',varargin{:});
        
       if newCost<pop(i).Cost
            pop(i).Position = z_2;
            pop(i).Cost = newCost;
            
            if newCost<BestSol.Cost
               BestSol=pop(i);
            end
       end
        Initial_Value = chaos_value;  % Update initial value for next generation
    end % second 
    %Communication strategy
    if is_communication>50
        is_communication = 0;
        
        % first pop best quarter
        % pop(1:first_pop_num).Cost
        popcost = zeros(nPop);
        for i =1:nPop
            popcost(i) = pop(i).Cost;
        end
        [firstpop,first_ind] = sort(popcost(1:first_pop_num));
%         firstbest_ind = first_ind(1:round(first_pop_num/2));
%         firstworst_ind = first_ind(round(first_pop_num/2)+1:first_pop_num);
        
        % second pop best worst quarter
       [secondpop,second_ind] = sort(popcost(first_pop_num+1:nPop));
%         secondbest_ind = second_ind(1:round(second_pop_num/2));
%         secondworst_ind = second_ind(round(second_pop_num/2)+1:second_pop_num);
        %Exchange
        pop(second_ind(end)) = pop(first_ind(1));
        pop(first_ind(end)) = pop(second_ind(1));
    end
    
        is_communication = is_communication +1;
        fitcount = fitcount + nPop;
        % Update Best Cost
        %     BestCost(it)=BestSol.Cost;

        % Show Iteration Information
        %     disp(['Iteration ' num2str(it) ': Best Cost = ' num2str(BestCost(it))]);

        value_DE_chaotic(count)=BestSol.Cost;
        gbestval = BestSol.Cost;
        gbest = BestSol;
        
end % genearation loop end
disp(strcat('cfo_value_DE_chaotic : Total number of iterations=',num2str(count)));
save('DE_chaotic.mat','value_DE_chaotic');
% %% Show Results
% 
% figure;
% %plot(BestCost);
% semilogy(BestCost, 'LineWidth', 2);
% xlabel('Iteration');
% ylabel('Best Cost');
% grid on;

end
